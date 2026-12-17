#ifndef WEBSOCKET_H
#define WEBSOCKET_H

#include <string.h>

// https://developer.espressif.com/blog/getting-started-with-wifi-on-esp-idf/#part-2-using-the-wi-fi-apis

#include <esp_log.h>
#include <esp_wifi.h>
#include <esp_system.h>
#include <nvs_flash.h>
#include <sys/param.h>
#include "esp_netif.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "nvs.h"

#include <esp_http_server.h>

typedef enum {
	WIFI_CMD_CONNECT_AUTO,
	WIFI_CMD_CONNECT,
	WIFI_CMD_STOP,
	WIFI_CMD_FORGET,
} wifi_cmd_t;

typedef struct {
	wifi_cmd_t cmd;
	char ssid[32];
	char pwd[64];
	uint8_t save;
} wifi_ctx_t;

#define HTTPD_WS_CONTINUE       0x00U
#define HTTPD_WS_FIN_BIT        0x80U
#define HTTPD_WS_OPCODE_BITS    0x0fU
#define HTTPD_WS_MASK_BIT       0x80U
#define HTTPD_WS_LENGTH_BITS    0x7fU

typedef struct custom_ws_frame_static {
	size_t len;
	httpd_ws_type_t type;
	union {
		struct {
			uint8_t dummy[8];
			uint8_t header[2];
		} small;
		struct {
			uint8_t dummy[6];
			uint8_t header[4];
		} medium;
		struct {
			uint8_t header[10];
		} large;
	};
	uint8_t payload[268];
} custom_ws_frame_static_t;

esp_err_t wifi_init();
void wifi_please_start(wifi_ctx_t * ctx);
void wifi_please_stop(uint8_t forget);
esp_err_t wifi_start(char* ssid, char* password, uint8_t save);
esp_err_t wifi_stop();
void webserver_init();
httpd_handle_t start_webserver();
esp_err_t stop_webserver(httpd_handle_t server);
esp_err_t ws_send_frame_static(httpd_req_t *req, custom_ws_frame_static_t *frame);
void mdns_start();

#endif
