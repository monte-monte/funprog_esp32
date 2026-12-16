#ifndef FUNPROG_PORT_H
#define FUNPROG_PORT_H
#include "sdkconfig.h"

#if DEBUG_PRINT
#if defined(CONFIG_USB_OTG_SUPPORTED) && CONFIG_USB_OTG_SUPPORTED==1
#define FUN_PRINTF_DEBUG(format, args...) uprintf(format, ##args)
#else
#define FUN_PRINTF_DEBUG(format, args...) printf(format, ##args)
#endif
#else
#define FUN_PRINTF_DEBUG(format, args...)
#endif

#if defined(LED_PIN)
#define STATUS_LED_ON do {GPIO_SET = 1<<LED_PIN;} while(0)
#define STATUS_LED_OFF do {GPIO_CLEAR = 1<<LED_PIN;} while(0)
#else
#define STATUS_LED_ON
#define STATUS_LED_OFF
#endif

#define POWER_SETUP

#define POWER_ON do {GPIO_SET = pinmaskpower; \
					           GPIO_ENABLE_SET = pinmaskpower; \
					           GPIO_ENABLE_SET = state.pinmaskD; \
					           GPIO_ENABLE_SET = state.pinmaskC; \
					           GPIO_SET = state.pinmaskD;} while(0)

#if defined(BOARD_CNLOHR)
#define POWER_OFF do {gpio_matrix_out( GPIO_NUM(MULTI2_PIN), 254, 1, 0 ); \
					        GPIO.out_w1tc = state.pinmaskD; \
					        GPIO.out_w1tc = state.pinmaskC; \
					        GPIO.enable_w1ts = state.pinmaskD; \
					        GPIO.enable_w1ts = state.pinmaskC; \
					        GPIO.enable_w1tc = pinmaskpower; \
					        GPIO.out_w1tc = pinmaskpower;} while(0)
#else
#define POWER_OFF do {GPIO_CLEAR = state.pinmaskD; \
					            GPIO_CLEAR = state.pinmaskC; \
					            GPIO_ENABLE_SET = state.pinmaskD; \
					            GPIO_ENABLE_SET = state.pinmaskC; \
					            GPIO_ENABLE_CLEAR = pinmaskpower; \
					            GPIO_CLEAR = pinmaskpower;} while(0)
#endif

#define DELAY_US(n) esp_rom_delay_us(n)
#define DELAY_MS(n) esp_rom_delay_us(n*1000)

// #define SLOW_DOWN_PROTOCOL if( state.t1coeff < 12 ) state.t1coeff = 12

// Platform dependatnt attribute to put functions in RAM
#define IRAM IRAM_ATTR

#if defined(MCO_FUNCTION) && MCO_FUNCTION==1
void EnableMCO( int use_apll, int sdm0, int sdm1, int sdm2, int odiv )
{
	// Output clock on P2.

	// Maximize the drive strength.
	gpio_set_drive_capability( GPIO_NUM(MULTI2_PIN), GPIO_DRIVE_CAP_2 );

	// Use the IO matrix to create the inverse of TX on pin 17.
	gpio_matrix_out( GPIO_NUM(MULTI2_PIN), CLK_I2S_MUX_IDX, 1, 0 );

	periph_module_enable( PERIPH_I2S0_MODULE );

	// Configures APLL = 480 / 4 = 120
	// 40 * (SDM2 + SDM1/(2^8) + SDM0/(2^16) + 4) / ( 2 * (ODIV+2) );
	// Datasheet recommends that numerator does not exceed 500MHz.
	REG_SET_FIELD( RTC_CNTL_ANA_CONF_REG, RTC_CNTL_PLLA_FORCE_PD, use_apll ? 0 : 1 );
	REG_SET_FIELD( RTC_CNTL_ANA_CONF_REG, RTC_CNTL_PLLA_FORCE_PU, use_apll ? 1 : 0 );

	if( use_apll )
	{
		REGI2C_WRITE_MASK(I2C_APLL, I2C_APLL_DSDM2, sdm2);
		REGI2C_WRITE_MASK(I2C_APLL, I2C_APLL_DSDM0, sdm0);
		REGI2C_WRITE_MASK(I2C_APLL, I2C_APLL_DSDM1, sdm1);
		REGI2C_WRITE(I2C_APLL, I2C_APLL_SDM_STOP, CLK_LL_APLL_SDM_STOP_VAL_1);
		REGI2C_WRITE(I2C_APLL, I2C_APLL_SDM_STOP, CLK_LL_APLL_SDM_STOP_VAL_2_REV1);
		REGI2C_WRITE_MASK(I2C_APLL, I2C_APLL_OR_OUTPUT_DIV, odiv);
		WRITE_PERI_REG( I2S_CLKM_CONF_REG(0), (1<<I2S_CLK_SEL_S) | (1<<I2S_CLK_EN_S) | (0<<I2S_CLKM_DIV_A_S) | (0<<I2S_CLKM_DIV_B_S) | (2<<I2S_CLKM_DIV_NUM_S) );
	}
	else
	{
		// fI2S = fCLK / ( N + B/A )
		// DIV_NUM = N
		// Note I2S_CLKM_DIV_NUM minimum = 2 by datasheet.  Less than that and it will ignoreeee you.
		WRITE_PERI_REG( I2S_CLKM_CONF_REG(0), (2<<I2S_CLK_SEL_S) | (1<<I2S_CLK_EN_S) | (0<<I2S_CLKM_DIV_A_S) | (0<<I2S_CLKM_DIV_B_S) | (1<<I2S_CLKM_DIV_NUM_S) );  // Minimum reduction, 2:1
	}
}
#endif

#include "settings.h"
#if !defined(CONFIG_USB_OTG_SUPPORTED) || CONFIG_USB_OTG_SUPPORTED==0
#include "fun_serial.h"
#include "programmer.h"
#endif

#if defined(WEBSOCKET_INTERFACE) && WEBSOCKET_INTERFACE==1
#include "websocket.h"
#endif

#if defined(USE_CDC_UART) && USE_CDC_UART
extern void enable_uart(uint8_t enable);
#endif

static void VendorCommand( const char* buffer, int16_t len )
{
#if defined(USE_CDC_UART) && USE_CDC_UART
	if( len > 1 && (buffer[0] == 'u' || buffer[0] == 'U') )
	{
		uint8_t state = 0;
		if( buffer[1] == '0' )
		{
			enable_uart(0);
			state = 0;
		}
		else if( buffer[1] == '1' )
		{
			enable_uart(1);
			state = 1;
		}
		FUN_PRINTF_DEBUG("Turning UART %s\n", state?"on":"off");
		if( buffer[0] == 'U' )
		{
			FUN_PRINTF_DEBUG("Storing setting to flash\n");
			SET_UART_SETTING(state);
			nvs_set_u8(storage, "settings", settings);
			esp_err_t err = nvs_commit(storage);
			if( err != ESP_OK )
			{
				FUN_PRINTF_DEBUG("Error (%s) saving settings to NVS!", esp_err_to_name(err));
			}
		};
		return;
	}
#endif

#if !defined(CONFIG_USB_OTG_SUPPORTED) || CONFIG_USB_OTG_SUPPORTED==0
	if (buffer[0] == 'b' || buffer[0] == 'B')
	{
		if (programmer_busy != PROGRAMMER_BUSY_SERIAL) return;
		char byte = 0;
#if defined(USE_SERIAL_JTAG) && USE_SERIAL_JTAG
		usb_serial_jtag_write_bytes("?", 1, pdMS_TO_TICKS(5000));
		if (!usb_serial_jtag_read_bytes(&byte, 1, pdMS_TO_TICKS(5000))) return;
		usb_serial_jtag_write_bytes("!", 1, pdMS_TO_TICKS(5000));
#else
		char buf[11];
		if (len > 11) len = 11;
		memcpy(buf, buffer+1, len-1);
		buf[10] = '\0';
		uint32_t new_baud = atol(buf);
		
		if (new_baud)
		{
			uart_write_bytes(UART_PORT_NUM, "?", 1);
			if (!uart_read_bytes(UART_PORT_NUM, &byte, 1, pdMS_TO_TICKS(5000))) return;
			uart_write_bytes(UART_PORT_NUM, "!", 1);
			uart_wait_tx_done(UART_PORT_NUM, pdMS_TO_TICKS(5000));
			uart_set_baudrate(UART_PORT_NUM, new_baud);
		}
		else
		{
			uart_write_bytes(UART_PORT_NUM, "!", 1);
		}
#endif
		return;
	}
#endif
#if defined(WEBSOCKET_INTERFACE) && WEBSOCKET_INTERFACE==1
	if (buffer[0] == 'w' || buffer[0] == 'W')
	{
		// Can move wifi connecting stuff to a separate task/thread
		// But at the moment I think I want it to block programmer
		// instead of doing it in the background.
		if (len == 1)
		{
			if (buffer[0] == 'W')
			{
        FUN_PRINTF_DEBUG("WiFi Stop\n");
				wifi_please_stop(1);
			}
      else
      {
        FUN_PRINTF_DEBUG("WiFi Stop and forget\n");
        wifi_please_stop(0);
      }
		}
		if (len < 3) return;
		if (len > 99) return;

    wifi_ctx_t new_ctx;
    new_ctx.cmd = WIFI_CMD_CONNECT;
		memset(new_ctx.ssid, 0, sizeof(new_ctx.ssid));
		memset(new_ctx.pwd, 0, sizeof(new_ctx.pwd));
    
		char * p = strstr(buffer+2, ":");
		uint8_t to_copy = (uint32_t)p-((uint32_t)buffer+2);
		
    if (!to_copy || to_copy > sizeof(new_ctx.ssid)) return;

		memcpy(new_ctx.ssid, buffer+2, to_copy);

		to_copy = len-((uint32_t)p+1-(uint32_t)buffer);

		if (to_copy && to_copy <= sizeof(new_ctx.pwd))
		{
			memcpy(new_ctx.pwd, p+1, to_copy);
		}

		FUN_PRINTF_DEBUG("ssid: %s\n", new_ctx.ssid);
		FUN_PRINTF_DEBUG("password: %s, length: %d\n", new_ctx.pwd, strlen(new_ctx.pwd));
		
    if (buffer[0] == 'w') new_ctx.save = 0;
		else if (buffer[0] == 'W') new_ctx.save = 1;

    wifi_please_start(&new_ctx);
		return;
	}
#endif
#if defined(ENABLE_RGB) && ENABLE_RGB
	if( len > 1 && (buffer[0] == 'a' || buffer[0] == 'A') )
	{
		uint8_t state = 0;
		if( buffer[1] == '0' )
		{
			enable_animation(0);
			state = 0;
		}
		else if( buffer[1] == '1' )
		{
			enable_animation(1);
			state = 1;
		}
		FUN_PRINTF_DEBUG("Turning animation %s\n", state?"on":"off");
		if( buffer[0] == 'A' )
		{
			FUN_PRINTF_DEBUG("Storing setting to flash\n");
			SET_ANIMATION_SETTING(state);
			nvs_set_u8(storage, "settings", settings);
			esp_err_t err = nvs_commit(storage);
			if( err != ESP_OK )
			{
				FUN_PRINTF_DEBUG("Error (%s) saving settings to NVS!", esp_err_to_name(err));
			}
		};
    return;
	}
	else if( len > 1 && (buffer[0] == 'l' || buffer[0] == 'L') )
	{
		char brightness_buffer[4];
		memcpy(brightness_buffer, buffer+1, 3);
		brightness_buffer[3] = '\0';
		uint8_t brightness = atoi(brightness_buffer);
		FUN_PRINTF_DEBUG("Setting max brightness to %u\n", brightness);
		leds_set_max_brightness(brightness);
		if( buffer[0] == 'B' )
		{
			FUN_PRINTF_DEBUG("Storing setting to flash\n");
			nvs_set_u8(storage, "max_brightness", brightness);
			esp_err_t err = nvs_commit(storage);
			if( err != ESP_OK )
			{
				FUN_PRINTF_DEBUG("Error (%s) saving brightness settings to NVS!\n", esp_err_to_name(err));
			}
		}
    return;
	}

	if( len > 128 ) return;
	char* char_pointer;
	char cmd_buffer[128];
	memcpy( cmd_buffer, buffer, len );
	char_pointer = strtok( cmd_buffer, ":" );
	uint8_t int_buffer[128];
	int pos = 0;
	while (char_pointer != NULL && pos < 128) {
		int_buffer[pos++] = atoi(char_pointer);
		char_pointer = strtok(NULL, ":");
	}
	// FUN_PRINTF_DEBUG("pos = %d, r%d g%d b%d\n", pos, int_buffer[0], int_buffer[1], int_buffer[2]);
	if( pos == 3 )
	{
		leds_set_color8(int_buffer[0], int_buffer[1], int_buffer[2]);
	}
	else if( pos == 9 )
	{
		led_set_color8(0, int_buffer[0], int_buffer[1], int_buffer[2]);
		led_set_color8(1, int_buffer[3], int_buffer[4], int_buffer[5]);
		led_set_color8(2, int_buffer[6], int_buffer[7], int_buffer[8]);
	}
#endif
}

static void ExitProgrammer()
{
	FUN_PRINTF_DEBUG("ExitProgrammer\n");
  esp_event_post(FUNPROG_EVENT, FUNPROG_EVENT_PROGRAMMER_EXIT, NULL, 0, portMAX_DELAY);
}
#endif
