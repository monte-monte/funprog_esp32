set(UART_TARGETS "esp32" "esp32c2")
set(JTAG_TARGETS "esp32c3" "esp32c5" "esp32c6")
set(USB_TARGETS "esp32s2" "esp32s3")

if(IDF_TARGET IN_LIST UART_TARGETS)
  list(APPEND srcs "fun_serial.c")
  set(EXCLUDE_COMPONENTS tinyusb)
elseif(IDF_TARGET IN_LIST USB_TARGETS)
  list(APPEND srcs "advanced_usb_control.c")
  list(APPEND reqs "esp_tinyusb tinyusb")
elseif(IDF_TARGET IN_LIST JTAG_TARGETS)
  list(APPEND srcs "fun_serial.c")
  list(APPEND reqs "efuse")
  set(EXCLUDE_COMPONENTS tinyusb)
endif()

idf_component_register(SRCS "main.c" "programmer.c" "rgb.c" "websocket.c" ${srcs}
                    INCLUDE_DIRS "."
                    REQUIRES driver spi_flash led_strip nvs_flash esp_wifi esp_http_server mdns ${reqs}
                    )

set_source_files_properties(programmer.c PROPERTIES COMPILE_FLAGS -Wno-error=unused-label)
