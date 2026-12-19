#include "programmer.h"

uint32_t pinmaskpower;
volatile uint8_t programmer_busy;

#if defined(MCO_FUNCTION) && MCO_FUNCTION==1
#include "soc/gpio_sig_map.h"
#include "soc/i2s_reg.h"
#include "esp_private/periph_ctrl.h"
#endif

#include "funprog_port.h"
#include "../ch32fun/minichlink/funprog/funprog_rvswdio.h"
#include "bitbang_rvswdio_esp32.h"

#if CH5xx_SUPPORT
#include "../ch32fun/minichlink/funprog/funprog_ch5xx.h"
#endif

#if UPDI_SUPPORT
#include "../ch32fun/minichlink/funprog/funprog_updi.h"
#include "bitbang_updi_esp32s2.h"
#endif

#include "../ch32fun/minichlink/funprog/funprog_logic.h"

ESP_EVENT_DEFINE_BASE(FUNPROG_EVENT);

void programmer_event_handler(void * arg, esp_event_base_t event_base, int32_t event_id, void * event_data)
{
  if (event_base == FUNPROG_EVENT && event_id == FUNPROG_EVENT_PROGRAMMER_EXIT)
  {
    FUN_PRINTF_DEBUG("Programmer not busy anymore\n");
    programmer_busy = 0;
#if (defined(WEB_INTERFACE) && WEB_INTERFACE==1) || (defined(WEBSOCKET_INTERFACE) && WEBSOCKET_INTERFACE==1)
    wifi_please_start(NULL);
#endif
  }
}

void programmer_setup()
{
	REG_WRITE( IO_MUX_REG(SWIO_PIN), 1UL<<FUN_IE_S | 1UL<<FUN_PU_S | 1UL<<FUN_DRV_S );  //Additional pull-up, 10mA drive.  Optional: 10k pull-up resistor. This is the actual SWIO.
	REG_WRITE( IO_MUX_REG(SWCLK_PIN), 1UL<<FUN_IE_S | 1UL<<FUN_PU_S | 1UL<<FUN_DRV_S );  //Additional pull-up, 10mA drive.  Optional: 10k pull-up resistor. This is the actual SWCLK.
#if defined(VDD3V3_EN_PIN)
	REG_WRITE( IO_MUX_REG(VDD3V3_EN_PIN), 1UL<<FUN_IE_S | 1UL<<FUN_PD_S | 3<<FUN_DRV_S );  //VCC for part 40mA drive.
	pinmaskpower = 1UL<<VDD3V3_EN_PIN;
#endif
#if defined(VDD5V_EN_PIN)
	REG_WRITE( IO_MUX_REG(VDD5V_EN_PIN), 1UL<<FUN_IE_S | 1UL<<FUN_PD_S | 3<<FUN_DRV_S );  //5V for part 40mA drive.
	pinmaskpower |= 1UL<<VDD5V_EN_PIN;
#endif

#if defined(SWIO_PU_PIN)
	REG_WRITE( IO_MUX_REG(SWIO_PU_PIN), 1UL<<FUN_IE_S | 1UL<<FUN_PU_S | 1UL<<FUN_DRV_S );
	GPIO_SET = 1UL<<SWIO_PU_PIN;
	GPIO_ENABLE_SET = 1UL<<SWIO_PU_PIN;
#endif

#if defined(SWCLK_PU_PIN)
	REG_WRITE( IO_MUX_REG(SWCLK_PU_PIN), 1UL<<FUN_IE_S | 1UL<<FUN_PU_S | 1UL<<FUN_DRV_S );
	GPIO_SET = 1UL<<SWCLK_PU_PIN;
	GPIO_ENABLE_SET = 1UL<<SWCLK_PU_PIN;
#endif

#if defined(LED_PIN)
	GPIO_ENABLE_SET = 1UL<<LED_PIN;
#endif

	memset( &state, 0, sizeof( state ) );
	state.pinmaskD = 1UL<<SWIO_PIN;
	state.pinmaskC = 1UL<<SWCLK_PIN;

	GPIO_SET = pinmaskpower;
	GPIO_ENABLE_SET = pinmaskpower;

	rtc_cpu_freq_config_t m;
	rtc_clk_cpu_freq_get_config( &m );

#if defined(UPDI_SUPPORT) && UPDI_SUPPORT
	memset( &updi, 0, sizeof( updi ) );
	updi.pinmask = ( 1UL<<SWIO_PIN );
	updi.pinmaskpower = pinmaskpower;
	GPIO_SET = state.pinmaskD;
	GPIO_ENABLE_SET = state.pinmaskD;
	updi.clocks_per_bit = UPDIComputeClocksPerBit( m.freq_mhz, 115200 );
#endif

	esp_rom_delay_us(5000);

  esp_event_handler_instance_register(FUNPROG_EVENT, ESP_EVENT_ANY_ID, &programmer_event_handler, NULL, NULL);
  ESP_LOGI("Prog", "end of programmer_setup");
}

void teardown()
{
	// Power-Down
	GPIO_CLEAR = 1UL<<SWIO_PIN;
	GPIO_SET = 1UL<<SWIO_PIN;
	GPIO_CLEAR = pinmaskpower;
	GPIO_CLEAR = 1UL<<SWIO_PU_PIN;
}

#if defined(USB_HID_INTERFACE) && USB_HID_INTERFACE==1
uint8_t retbuff[264];
int retisready = 0;

int16_t funprog_usb_feature_report( uint8_t * buffer, uint16_t reqlen, uint8_t is_get )
{
	if( is_get )
	{
		if( retisready < 0 ) { buffer[0] = 0xff; return reqlen; }
		
		int len = retisready;
		FUN_PRINTF_DEBUG( "IRQORET: %d\n", len );
		if( len > reqlen-1 ) len = reqlen-1;
		memcpy( buffer, retbuff, len+1 );
		buffer[0] = len&0xff;
		retisready = -1;
		return reqlen;
	}
	
	// Is send.
	// buffer[0] is the request ID.
	if (programmer_busy == PROGRAMMER_BUSY_USB || !programmer_busy) {
		programmer_busy = PROGRAMMER_BUSY_USB;
		retisready = HandleCommandBuffer( buffer+1, reqlen-1, retbuff+1, sizeof(retbuff) - 1 );
	}
	return 0;
}

void sandbox_tick()
{
	//esp_rom_delay_us(100);
}
#endif

#if defined(WEBSOCKET_INTERFACE) && WEBSOCKET_INTERFACE==1
#include <netinet/tcp.h>   // TCP_NODELAY
#include "lwip/sockets.h"

uint8_t ws_in_buffer[268];
custom_ws_frame_static_t ws_out;

esp_err_t ws_funprog_handler(httpd_req_t *req)
{
	if (req->method == HTTP_GET) {
		int fd = httpd_req_to_sockfd(req);

		int nodelay = 1;
		// This is crucial to achieve good performance
		setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &nodelay, sizeof(nodelay));
		
		FUN_PRINTF_DEBUG("Handshake done, the new connection was opened\n");
		return ESP_OK;
	}

	httpd_ws_frame_t ws_pkt;
	memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));
	ws_pkt.type = HTTPD_WS_TYPE_BINARY;
	/* Set max_len = 0 to get the frame len */
	esp_err_t ret = httpd_ws_recv_frame(req, &ws_pkt, 0);
	
	if (ret != ESP_OK) {
		FUN_PRINTF_DEBUG("httpd_ws_recv_frame failed to get frame len with %d\n", ret);
		return ret;
	}
	
	if (ws_pkt.len) {
		/* ws_pkt.len + 1 is for NULL termination as we are expecting a string */
		ws_pkt.payload = ws_in_buffer;
		/* Set max_len = ws_pkt.len to get the frame payload */
		ret = httpd_ws_recv_frame(req, &ws_pkt, ws_pkt.len);
		if (ret != ESP_OK) {
			FUN_PRINTF_DEBUG("httpd_ws_recv_frame failed with %d\n", ret);
			return ret;
		}
		// FUN_PRINTF_DEBUG("Got packet with message: %s\n", ws_pkt.payload);
	}
	
	if (ws_pkt.type == HTTPD_WS_TYPE_BINARY) {
		ws_out.type = HTTPD_WS_TYPE_BINARY;
		if (programmer_busy == PROGRAMMER_BUSY_WEBSOCKET || !programmer_busy) {
			programmer_busy = PROGRAMMER_BUSY_WEBSOCKET;
			unsigned len = HandleCommandBuffer(ws_in_buffer+2, ws_pkt.len-2, ws_out.payload+2, sizeof(ws_out.payload) - 2);
			ws_out.payload[0] = (len>>8)&0xff;
			ws_out.payload[1] = len&0xff;
			ws_out.len = len + 2;
		} else {
			ws_out.len = 1;
			ws_out.payload[0] = 0xff;
		}
	}

	ret = ws_send_frame_static(req, &ws_out);
	if (ret != ESP_OK) {
		FUN_PRINTF_DEBUG("httpd_ws_send_frame failed with %d\n", ret);
	}
	return ret;
}
#endif

#if !defined(CONFIG_USB_OTG_SUPPORTED) || CONFIG_USB_OTG_SUPPORTED==0
#include "fun_serial.h"

// Should I move these to the stack inside the uart_task?
uint8_t uart_in_buffer[SERIAL_BUF_SIZE];
uint8_t uart_out_buffer[SERIAL_BUF_SIZE];

void uart_task(void *arg)
{
	char c = PROGRAMMER_TYPE;

	while (programmer_busy);

#if defined(USE_SERIAL_JTAG) && USE_SERIAL_JTAG
	usb_serial_jtag_write_bytes("!", 1, pdMS_TO_TICKS(1000));
	usb_serial_jtag_write_bytes(&c, 1, pdMS_TO_TICKS(1000));
#else
	uart_write_bytes(UART_PORT_NUM, "!", 1);
	while( uart_wait_tx_done(UART_PORT_NUM, pdMS_TO_TICKS(5000)) );
	uart_write_bytes(UART_PORT_NUM, &c, 1);
	while( uart_wait_tx_done( UART_PORT_NUM, pdMS_TO_TICKS(5000)) );
#endif

	while (1) {
		int len = 0;
#if defined(USE_SERIAL_JTAG) && USE_SERIAL_JTAG
		int bytes = usb_serial_jtag_read_bytes(uart_in_buffer, 2, pdMS_TO_TICKS(10));
#else
		int bytes = uart_read_bytes(UART_PORT_NUM, uart_in_buffer, 2, pdMS_TO_TICKS(10));
#endif
		
		if( bytes == 2 )
		{
			programmer_busy = PROGRAMMER_BUSY_SERIAL;
			len = uart_in_buffer[0]<<8 | uart_in_buffer[1];
			bytes = 0;
read_bytes:
#if defined(USE_SERIAL_JTAG) && USE_SERIAL_JTAG
			bytes += usb_serial_jtag_read_bytes(uart_in_buffer+2+bytes, len, pdMS_TO_TICKS(1000));
#else
			bytes += uart_read_bytes(UART_PORT_NUM, uart_in_buffer+2+bytes, len, pdMS_TO_TICKS(1000));
#endif
			// FUN_PRINTF_DEBUG("bytes = %u, len = %u\n", bytes, len);
			// for( int i = 0; i < len+1; i++)
			// {
			// 	FUN_PRINTF_DEBUG("%02x ", uart_in_buffer[i]);
			// }
			// FUN_PRINTF_DEBUG("\n");
			if( bytes >= len )	
			{
				unsigned ret = HandleCommandBuffer(uart_in_buffer+2, len, uart_out_buffer+2, sizeof(uart_out_buffer)-2);
				// FUN_PRINTF_DEBUG("sending bytes: ");
				// for( int i = 0; i < uart_out_buffer[0]+1; i++)
				// {
				// 	FUN_PRINTF_DEBUG("%02x ", uart_out_buffer[i]);
				// }
				// FUN_PRINTF_DEBUG("\n");
				uart_out_buffer[0] = (ret>>8)&0xff;
				uart_out_buffer[1] = ret&0xff;
#if defined(USE_SERIAL_JTAG) && USE_SERIAL_JTAG
				usb_serial_jtag_write_bytes((const char *)uart_out_buffer, ret+2, pdMS_TO_TICKS(5000));
#else
				uart_write_bytes(UART_PORT_NUM, (const char *)uart_out_buffer, ret+2);
#endif
			} else {
				goto read_bytes;
			}
			memset(uart_in_buffer, 0, sizeof(uart_in_buffer));
		}
	}
}
#endif
