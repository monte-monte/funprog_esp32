#include "websocket.h"
#include "sdkconfig.h"
#include "funprog_config.h"
#include "advanced_usb_control.h"
#include "mdns.h"
#include "esp_mac.h"
#include "../ch32fun/minichlink/funprog/funprog_version.h"

#if DEBUG_PRINT
#if defined(CONFIG_USB_OTG_SUPPORTED) && CONFIG_USB_OTG_SUPPORTED==1
#define FUN_PRINTF_DEBUG(format, args...) uprintf(format, ##args)
#else
#define FUN_PRINTF_DEBUG(format, args...) printf(format, ##args)
#endif
#else
#define FUN_PRINTF_DEBUG(format, args...)
#endif

// // https://developer.espressif.com/blog/getting-started-with-wifi-on-esp-idf/#part-2-using-the-wi-fi-apis

#include <esp_http_server.h>
#include "lwip/sockets.h"

#define IF_NAME "websocket_if"

#define FUNPROG_WIFI_CONNECT_TIMEOUT 10000
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT BIT1

static const int WIFI_RETRY_ATTEMPT = 3;
static int wifi_retry_count = 0;
static uint8_t wifi_started = 0;
static uint8_t wifi_has_ip = 0;

QueueHandle_t wifi_q;

static esp_event_handler_instance_t ip_event_handler;
static esp_event_handler_instance_t wifi_event_handler;
static EventGroupHandle_t s_wifi_event_group = NULL;

static esp_netif_t *websocket_if = NULL;
static httpd_handle_t server = NULL;

extern esp_err_t ws_funprog_handler(httpd_req_t *req);

static const httpd_uri_t ws_uri = {
	.uri        = "/ws",
	.method     = HTTP_GET,
	.handler    = ws_funprog_handler,
	.user_ctx   = NULL,
	.is_websocket = true,
	.supported_subprotocol = "funprog",
};

static void wifi_connection_task(void * arg)
{
	while (1) {
		wifi_ctx_t ctx;
		if (!xQueueReceive(wifi_q, &ctx, portMAX_DELAY)) continue;

		switch (ctx.cmd)
		{
		case WIFI_CMD_CONNECT_AUTO:
			if (wifi_has_ip) break;
			if (wifi_started) wifi_stop();
			wifi_start(NULL, NULL, 1);
			break;
		
		case WIFI_CMD_CONNECT:
			if (wifi_started) wifi_stop();
			wifi_start(ctx.ssid, ctx.pwd, ctx.save);
			break;

		case WIFI_CMD_FORGET:
			FUN_PRINTF_DEBUG("Delete saved credentials\n");
			if (esp_wifi_restore() == ESP_ERR_WIFI_NOT_INIT)
			{
				wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
				esp_err_t ret = esp_wifi_init(&cfg);
				if (ret == ESP_OK) esp_wifi_restore();
			}
		case WIFI_CMD_STOP:
			wifi_stop();
			break;
		}
	}
}

void wifi_please_start(wifi_ctx_t * ctx)
{
	if (ctx == NULL || !strlen(ctx->ssid)) {
		wifi_ctx_t new_ctx = {.cmd = WIFI_CMD_CONNECT_AUTO};
		xQueueSend(wifi_q, &new_ctx, 0);
	} else {
		ctx->cmd = WIFI_CMD_CONNECT;
		xQueueSend(wifi_q, ctx, 0);		
	}
}

void wifi_please_stop(uint8_t forget)
{
	wifi_ctx_t new_ctx;
	if (forget) new_ctx.cmd = WIFI_CMD_FORGET;
	else new_ctx.cmd = WIFI_CMD_STOP;
	xQueueSend(wifi_q, &new_ctx, 0);
}

static void ip_event_cb(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
	FUN_PRINTF_DEBUG("Handling IP event, event code 0x%" PRIx32 "\n", event_id);
	switch (event_id)
	{
	case (IP_EVENT_STA_GOT_IP):
		ip_event_got_ip_t *event_ip = (ip_event_got_ip_t *)event_data;
#if defined(CONFIG_USB_OTG_SUPPORTED) && CONFIG_USB_OTG_SUPPORTED==1
		uprintf("Got IP: "IPSTR"\n", IP2STR(&event_ip->ip_info.ip));
#else
		printf("Got IP: "IPSTR"\n", IP2STR(&event_ip->ip_info.ip));
#endif
		
		wifi_retry_count = 0;
		wifi_has_ip = 1;
		xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
		break;
	case (IP_EVENT_STA_LOST_IP):
		FUN_PRINTF_DEBUG("Lost IP\n");
		break;
	default:
		FUN_PRINTF_DEBUG("IP event not handled\n");
		break;
	}
}

esp_err_t wifi_init()
{
  FUN_PRINTF_DEBUG("WiFi init...");
	esp_err_t ret = esp_netif_init();

	if (ret != ESP_OK) {
		FUN_PRINTF_DEBUG("Failed to initialize TCP/IP network stack\n");
		return ret;
	}

	if (websocket_if == NULL) {
		websocket_if = esp_netif_create_default_wifi_sta();
		if (websocket_if == NULL) {
			FUN_PRINTF_DEBUG("Failed to create default WiFi STA interface\n");
			return ESP_FAIL;
		}
	}

	wifi_q = xQueueCreate(3, sizeof(wifi_ctx_t));

	if (wifi_q == NULL)
	{
		FUN_PRINTF_DEBUG("Failed to register wifi connect queue\n");
		return ESP_FAIL;
	}

	if (xTaskCreate(wifi_connection_task, "wifi_connection", 4096, NULL, 5, NULL) != pdPASS)
	{
		FUN_PRINTF_DEBUG("Failed to create WiFi connect task\n");
		return ESP_FAIL;
	}

	FUN_PRINTF_DEBUG("done\n");
	return ESP_OK;
}

static void wifi_event_cb(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
	FUN_PRINTF_DEBUG("Handling Wi-Fi event, event code 0x%" PRIx32 ": ", event_id);

	switch (event_id)
	{
	case (WIFI_EVENT_WIFI_READY):
		FUN_PRINTF_DEBUG("Wi-Fi ready\n");
		break;
	case (WIFI_EVENT_SCAN_DONE):
		FUN_PRINTF_DEBUG("Wi-Fi scan done\n");
		break;
	case (WIFI_EVENT_STA_START):
		FUN_PRINTF_DEBUG("Wi-Fi started, connecting to AP...\n");
		esp_err_t ret = esp_wifi_connect();
		if (ret != ESP_OK) {
      FUN_PRINTF_DEBUG("Couldn't start connection process. %s\n", esp_err_to_name(ret));
    }
		break;
	case (WIFI_EVENT_STA_STOP):
		FUN_PRINTF_DEBUG("Wi-Fi stopped\n");
		break;
	case (WIFI_EVENT_STA_CONNECTED):
		FUN_PRINTF_DEBUG("Wi-Fi connected\n");
		break;
	case (WIFI_EVENT_STA_DISCONNECTED):
		FUN_PRINTF_DEBUG("Wi-Fi disconnected\n");
		if (wifi_retry_count < WIFI_RETRY_ATTEMPT) {
			FUN_PRINTF_DEBUG("Retrying to connect to Wi-Fi network...\n");
			esp_wifi_connect();
			wifi_retry_count++;
		} else {
			FUN_PRINTF_DEBUG("Failed to connect to Wi-Fi network\n");
			xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
		}
		break;
	case (WIFI_EVENT_STA_AUTHMODE_CHANGE):
		FUN_PRINTF_DEBUG("Wi-Fi authmode changed\n");
		break;
	default:
		FUN_PRINTF_DEBUG("Wi-Fi event not handled\n");
		break;
	}
}

esp_err_t wifi_start(char* ssid, char* password, uint8_t save)
{
	if (wifi_started) return ESP_OK;

	wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();

	esp_err_t ret = esp_wifi_init(&cfg);
	if (ret != ESP_OK) {
		FUN_PRINTF_DEBUG("Failed to initialize WiFi.\n");
		return ret;
	}

	ret = esp_wifi_set_mode(WIFI_MODE_STA);
	if (ret != ESP_OK) {
		FUN_PRINTF_DEBUG("Failed to set WiFi mode: %d\n", ret);
	}

	wifi_config_t wifi_config = {0};

	if (ssid) {
		esp_wifi_set_storage(save?WIFI_STORAGE_FLASH:WIFI_STORAGE_RAM); // default is WIFI_STORAGE_FLASH
		wifi_config.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
		wifi_config.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
		wifi_config.sta.threshold.rssi = -127;
		wifi_config.sta.threshold.authmode = WIFI_AUTH_OPEN;

		strncpy((char*)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid));
		if (password) strncpy((char*)wifi_config.sta.password, password, sizeof(wifi_config.sta.password));
		esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
	} else {
		esp_wifi_set_storage(WIFI_STORAGE_FLASH); // default is WIFI_STORAGE_FLASH
		ret = esp_wifi_get_config(WIFI_IF_STA, &wifi_config);
		if (ret != ESP_OK || strlen((char*)wifi_config.sta.ssid) == 0) {
			FUN_PRINTF_DEBUG("No saved credentials for Wi-Fi\n");
			wifi_stop();
			return ESP_FAIL;
		}
	}

	esp_wifi_set_ps(WIFI_PS_NONE); // default is WIFI_PS_MIN_MODEM

	s_wifi_event_group = xEventGroupCreate();

	ret = esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_cb, NULL, &wifi_event_handler);
	if (ret != ESP_OK) {
		FUN_PRINTF_DEBUG("Failed to register WiFi event: %s\n", esp_err_to_name(ret));
	}
	
	ret = esp_event_handler_instance_register(IP_EVENT, ESP_EVENT_ANY_ID, &ip_event_cb, NULL, &ip_event_handler);
	if (ret != ESP_OK) {
		FUN_PRINTF_DEBUG("Failed to register IP event: %s\n", esp_err_to_name(ret));
	}
	FUN_PRINTF_DEBUG("Connecting to Wi-Fi network: %s\n", wifi_config.sta.ssid);
	ret = esp_wifi_start();
	if (ret != ESP_OK) {
		FUN_PRINTF_DEBUG("Failed to start WiFi %s\n", esp_err_to_name(ret));
		wifi_stop();
		return ESP_FAIL;
	}

	EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group, WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
	                                      pdFALSE, pdFALSE, pdMS_TO_TICKS(FUNPROG_WIFI_CONNECT_TIMEOUT));

	if (bits & WIFI_CONNECTED_BIT) {
		FUN_PRINTF_DEBUG("Connected to Wi-Fi network: %s\n", wifi_config.sta.ssid);
		wifi_started = 1;
		return ESP_OK;
	} else if (bits & WIFI_FAIL_BIT) {
		FUN_PRINTF_DEBUG("Failed to connect to Wi-Fi network: %s\n", wifi_config.sta.ssid);
		wifi_stop();
		return ESP_FAIL;
	}

	FUN_PRINTF_DEBUG("Unexpected Wi-Fi error\n");
	wifi_stop();
	return ESP_FAIL;
}

esp_err_t wifi_stop()
{
	esp_err_t ret = esp_event_handler_instance_unregister(IP_EVENT, ESP_EVENT_ANY_ID, ip_event_handler);
	ret = esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event_handler);

	if (s_wifi_event_group)
	{
		vEventGroupDelete(s_wifi_event_group);
		s_wifi_event_group = NULL;
	}

	ret = esp_wifi_stop();
	if (ret == ESP_ERR_WIFI_NOT_INIT) {
		FUN_PRINTF_DEBUG("Wi-Fi stack not initialized\n");
		return ret;
	}

	ip_event_handler = NULL;
	wifi_event_handler = NULL;

	ret = esp_wifi_deinit();
	wifi_started = 0;
	wifi_retry_count = 0;

	return ESP_OK;
}

esp_err_t ws_send_frame_static(httpd_req_t *req, custom_ws_frame_static_t *frame)
{
	httpd_handle_t hd = req->handle;
	int fd = httpd_req_to_sockfd(req);

	if (!frame) {
		FUN_PRINTF_DEBUG("Argument is invalid\n");
		return ESP_ERR_INVALID_ARG;
	}

	/* Prepare Tx buffer - maximum length is 14, which includes 2 bytes header, 8 bytes length, 4 bytes mask key */
	uint8_t tx_len = 0;
	uint8_t * start_of_buf = 0;
	
	if (frame->len <= 125) {
		// Set the `FIN` bit by default
		frame->small.header[0] = HTTPD_WS_FIN_BIT;
		frame->small.header[0] |= frame->type; // Type (opcode): 4 bits
		frame->small.header[1] = frame->len & 0x7fU; // Length for 7 bits
		// WebSocket server does not required to mask response payload, so leave the MASK bit as 0.
		// frame->small.header[1] &= (~HTTPD_WS_MASK_BIT);
		
		tx_len = 2;
		start_of_buf = &frame->small.header[0];
	} else if (frame->len > 125 && frame->len < UINT16_MAX) {
		frame->medium.header[0] = HTTPD_WS_FIN_BIT;
		frame->medium.header[0] |= frame->type;
		frame->medium.header[1] = 126; // Length for 16 bits
		frame->medium.header[2] = (frame->len >> 8U) & 0xffU;
		frame->medium.header[3] = frame->len & 0xffU;
		tx_len = 4;
		start_of_buf = &frame->medium.header[0];
	} else {
		frame->large.header[0] = HTTPD_WS_FIN_BIT;
		frame->large.header[0] |= frame->type;
		frame->large.header[1] = 127; // Length for 64 bits
		uint8_t shift_idx = sizeof(uint64_t) - 1; // Shift index starts at 7
		uint64_t len64 = frame->len; /* Raise variable size to make sure we won't shift by more bits
																		* than the length has (to avoid undefined behaviour) */
		for (int8_t idx = 2; idx <= 9; idx++) {
			// Now do shifting (be careful of endianness, i.e. when buffer index is 2, frame length shift index is 7)
			frame->large.header[idx] = (len64 >> (shift_idx * 8)) & 0xffU;
			shift_idx--;
		}
		tx_len = 10;
		start_of_buf = &frame->large.header[0];
	}

	// struct sock_db *sess = httpd_sess_get(hd, fd);
	// if (!sess) {
	// 	return ESP_ERR_INVALID_ARG;
	// }

	/* Send off header */
	// if (sess->send_fn(hd, fd, (const char *)start_of_buf, tx_len + frame->len, 0) < 0) {
	if (httpd_socket_send(hd, fd, (const char *)start_of_buf, tx_len + frame->len, 0) < 0) {
		FUN_PRINTF_DEBUG("Failed to send WS header\n");
		return ESP_FAIL;
	}

	// /* Send off payload */
	// if(frame->len > 0 && frame->payload != NULL) {
	// 	if (sess->send_fn(hd, fd, (const char *)frame->payload, frame->len, 0) < 0) {
	// 		ESP_LOGW(TAG, LOG_FMT("Failed to send WS payload"));
	// 		return ESP_FAIL;
	// 	}
	// }

	return ESP_OK;
}

static void disconnect_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
	httpd_handle_t* server = (httpd_handle_t*) arg;
	if (*server) {
		FUN_PRINTF_DEBUG("Stopping webserver\n");
		if (stop_webserver(*server) == ESP_OK) {
			*server = NULL;
		} else {
			FUN_PRINTF_DEBUG("Failed to stop http server\n");
		}
	}
}

static void connect_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
	httpd_handle_t* server = (httpd_handle_t*) arg;
	if (*server == NULL) {
		FUN_PRINTF_DEBUG("Starting webserver\n");
		*server = start_webserver();
	}
}

void webserver_init()
{
	esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &connect_handler, &server);
	esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, &disconnect_handler, &server);
	mdns_start();
}

httpd_handle_t start_webserver()
{
	httpd_config_t config = HTTPD_DEFAULT_CONFIG();

	// Start the httpd server
	FUN_PRINTF_DEBUG("Starting server on port: '%d'\n", config.server_port);
	esp_err_t ret = httpd_start(&server, &config);
	if (ret == ESP_OK) {
		// Registering the ws handler
		FUN_PRINTF_DEBUG("Registering URI handlers\n");
		httpd_register_uri_handler(server, &ws_uri);
		return server;
	}

	FUN_PRINTF_DEBUG("Error starting server! %s, heap = %lu\n", esp_err_to_name(ret), esp_get_free_heap_size());
	return NULL;
}

esp_err_t stop_webserver(httpd_handle_t server)
{
	// Stop the httpd server
	return httpd_stop(server);
}

void mdns_start()
{
#if defined(CONFIG_FUNPROG_HOSTNAME)
	const char * hostname = CONFIG_FUNPROG_HOSTNAME;
#else
	const char * hostname = "funprog";
#endif
	//initialize mDNS
	esp_err_t ret = mdns_init();
	//set mDNS hostname (required if you want to advertise services)
	ret = mdns_hostname_set(hostname);
	FUN_PRINTF_DEBUG("mdns hostname set to: [%s]\n", hostname);
	//set default mDNS instance name
	ret = mdns_instance_name_set(hostname);

	char version[8];
	snprintf(version, 8, "%u.%u", (uint8_t)PROGRAMMER_VERSION_MAJOR, (uint8_t)PROGRAMMER_VERSION_MINOR);
#if defined(CONFIG_IDF_TARGET_ESP32)
	char model[] = "ESP32";
#elif defined(CONFIG_IDF_TARGET_ESP32S2)
	char model[] = "ESP32-S2";
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
	char model[] = "ESP32-S3";
#elif defined(CONFIG_IDF_TARGET_ESP32C2)
	char model[] = "ESP32-C2";
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
	char model[] = "ESP32-C3";
#elif defined(CONFIG_IDF_TARGET_ESP32C5)
	char model[] = "ESP32-C5";
#elif defined(CONFIG_IDF_TARGET_ESP32C6)
	char model[] = "ESP32-C6";
#else
	char model[] = "No one knows";
#endif

	uint8_t mac_int[6];
	esp_read_mac(mac_int, ESP_MAC_WIFI_STA);
	char mac[18];
	sprintf(mac, "%02X:%02X:%02X:%02X:%02X:%02X", mac_int[0], mac_int[1], mac_int[2], mac_int[3], mac_int[4], mac_int[5]);

#if defined(CONFIG_FUNPROG_WEBSOCKET_LABEL)
	char label[16] = CONFIG_FUNPROG_WEBSOCKET_LABEL;
#else
	char label[16];
#endif
	//structure with TXT records
	mdns_txt_item_t serviceTxtData[4] = {
		{"version", version},
		{"model", model},
		{"mac", mac},
		{"label", label},
	};

	//initialize service
	ret = mdns_service_add("esp32funprog", "_funprog", "_tcp", 80, serviceTxtData, 4);

	// char label[16];
	nvs_handle_t websocket_storage;
	ret = nvs_open("websocket", NVS_READWRITE, &websocket_storage);
	if (ret != ESP_OK)
	{
		ESP_LOGE("Main", "Error (%s) opening websocket NVS handle!", esp_err_to_name(ret));
	}
	else
	{
		size_t label_len = sizeof(label)-1;
		ret = nvs_get_str(websocket_storage, "label", label, &label_len);
		if (ret == ESP_OK) {
			ESP_LOGI("MDNS", "Loaded label = %.16s\n", label);
			ret = mdns_service_txt_item_set("_funprog", "_tcp", "label", label);	
		} else if (ret != ESP_ERR_NVS_NOT_FOUND) {
			ESP_LOGE("MDNS", "Error (%s) reading MDNS label!\n", esp_err_to_name(ret));
		}
	}

	//add another TXT item
	// ret = mdns_service_txt_item_set("_funprog", "_tcp", "path", "/ws");
	//change TXT item value
	// ret = mdns_service_txt_item_set_with_explicit_value_len("_http", "_tcp", "u", "admin", strlen("admin"));
}
