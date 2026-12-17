#ifndef FUN_SERIAL_H
#define FUN_SERIAL_H

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "soc/uart_pins.h"
#include "sdkconfig.h"
#include "esp_log.h"
#include "funprog_config.h"
#if defined(USE_SERIAL_JTAG) && USE_SERIAL_JTAG
#include "driver/usb_serial_jtag.h"
#endif

#define UART_TXD                (U0TXD_GPIO_NUM)
#define UART_RXD                (U0RXD_GPIO_NUM)
#define UART_RTS                (-1)
#define UART_CTS                (-1)

#define UART_PORT_NUM           (0)
#define SERIAL_BAUD_RATE        (115200)
#define SERIAL_TASK_STACK_SIZE  (8192)

#define SERIAL_BUF_SIZE         (268)

void serial_init();

#endif
