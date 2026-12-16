#include "fun_serial.h"

void serial_init()
{
#if defined(USE_SERIAL_JTAG) && USE_SERIAL_JTAG
	usb_serial_jtag_driver_config_t usb_serial_jtag_config = {
		.rx_buffer_size = SERIAL_BUF_SIZE,
		.tx_buffer_size = SERIAL_BUF_SIZE,
	};
	esp_err_t ret = usb_serial_jtag_driver_install(&usb_serial_jtag_config);
	if (ret) ESP_LOGE("SERIAL","ret = %d\n", ret);
#else
	uart_config_t uart_config = {
		.baud_rate = SERIAL_BAUD_RATE,
		.data_bits = UART_DATA_8_BITS,
		.parity    = UART_PARITY_DISABLE,
		.stop_bits = UART_STOP_BITS_1,
		.flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
		.source_clk = UART_SCLK_DEFAULT,
	};
	int intr_alloc_flags = 0;

#if CONFIG_UART_ISR_IN_IRAM
	intr_alloc_flags = ESP_INTR_FLAG_IRAM;
#endif

	esp_err_t ret = uart_driver_install(UART_PORT_NUM, SERIAL_BUF_SIZE * 2, 0, 0, NULL, intr_alloc_flags);
	ret = uart_param_config(UART_PORT_NUM, &uart_config);
	ret = uart_set_pin(UART_PORT_NUM, UART_TXD, UART_RXD, UART_RTS, UART_CTS);
#endif
}
