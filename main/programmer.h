#ifndef PROGRAMMER_H
#define PROGRAMMER_H

#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "hal/clk_tree_ll.h"
#include "rom/gpio.h"
#include "soc/gpio_struct.h"
#include "esp_event.h"

#include "advanced_usb_control.h"
#include "pindefs.h"
#include "rgb.h"
#include "settings.h"
#include "funprog_config.h"

// #define DisableISR()            do { XTOS_SET_INTLEVEL(XCHAL_EXCM_LEVEL); portbenchmarkINTERRUPT_DISABLE(); } while (0)
// #define EnableISR()             do { portbenchmarkINTERRUPT_RESTORE(0); XTOS_SET_INTLEVEL(0); } while (0)

// static portMUX_TYPE s_swd_mux = portMUX_INITIALIZER_UNLOCKED;
// #define DisableISR()  portENTER_CRITICAL(&s_swd_mux)
// #define EnableISR()   portEXIT_CRITICAL(&s_swd_mux)
#define DisableISR portDISABLE_INTERRUPTS
#define EnableISR portENABLE_INTERRUPTS

ESP_EVENT_DECLARE_BASE(FUNPROG_EVENT);

typedef enum {
	FUNPROG_EVENT_PROGRAMMER_INIT,
	FUNPROG_EVENT_PROGRAMMER_EXIT,
} funprog_event_id_t;

#define PROGRAMMER_BUSY_SERIAL    1
#define PROGRAMMER_BUSY_USB       2
#define PROGRAMMER_BUSY_WEBSOCKET 3

extern volatile uint8_t programmer_busy;

void programmer_setup();
void teardown();
#if defined(USB_HID_INTERFACE) && USB_HID_INTERFACE==1
int16_t funprog_usb_feature_report( uint8_t * buffer, uint16_t reqlen, uint8_t is_get );
void sandbox_tick();

#if defined(WEBSOCKET_INTERFACE) && WEBSOCKET_INTERFACE==1
#include "websocket.h"
esp_err_t ws_funprog_handler(httpd_req_t *req);
#endif
#else
void uart_task(void * arg);
void uart_set_baud(uint32_t baud);
#endif

#endif
