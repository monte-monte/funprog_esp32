#ifndef FUNPROG_CONFIG_H
#define FUNPROG_CONFIG_H
#include "sdkconfig.h"

#if defined(CONFIG_FUNPROG_ENABLE_RGB)
#define ENABLE_RGB               1
#endif

#if CONFIG_USB_OTG_SUPPORTED==1
#if defined(CONFIG_FUNPROG_ENABLE_CDC)
#define USE_CDC_UART             1
#endif
#endif

#define OLD_SWD_SUPPORT          1

#if defined(CONFIG_FUNPROG_ENABLE_DEBUG)
#define DEBUG_PRINT              1
#else
#define DEBUG_PRINT              0
#endif

#define CH5xx_SUPPORT            1
#define CH5xx_EEPROM             1
#define CH5xx_OPTIONS            1
#define CH5xx_UNLOCK             1

#if defined(__XTENSA__)
#define UPDI_SUPPORT             1
#else
#define UPDI_SUPPORT             0
#endif

#if CONFIG_USB_OTG_SUPPORTED==1
#if defined(CONFIG_FUNPROG_ENABLE_USB)
#define USB_HID_INTERFACE        1
#define USB_VENDOR_INTERFACE     0
#endif
#define SERIAL_INTERFACE         0
#else
#define USB_HID_INTERFACE        0
#define USB_VENDOR_INTERFACE     0
#if defined(CONFIG_FUNPROG_ENABLE_SERIAL)
#define SERIAL_INTERFACE         1
#else
#define SERIAL_INTERFACE         0
#endif
#if CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32C5 || CONFIG_IDF_TARGET_ESP32C6
#define USE_SERIAL_JTAG          1
#endif
#endif

#if defined(CONFIG_FUNPROG_ENABLE_WEBSOCKET)
#define WEBSOCKET_INTERFACE      1
#else
#define WEBSOCKET_INTERFACE      0
#endif

#define WEB_INTERFACE            0
#define BLE_INTERFACE            0

#define PROGRAMMER_TYPE_UNKNOWN  0
#define PROGRAMMER_TYPE_ESP32S2  1
#define PROGRAMMER_TYPE_CH32V003 2
#define PROGRAMMER_TYPE_CH570    3
#define PROGRAMMER_TYPE_ESP32    4
#define PROGRAMMER_TYPE_SWADGE   5

#if defined(CONFIG_IDF_TARGET_ESP32S2) && CONFIG_IDF_TARGET_ESP32S2
#define MCO_FUNCTION             1
#define PROGRAMMER_TYPE          PROGRAMMER_TYPE_ESP32S2
#else
#define MCO_FUNCTION             0
#define PROGRAMMER_TYPE          PROGRAMMER_TYPE_ESP32
#endif

#define HAS_MCO_FUNCTION         (MCO_FUNCTION << 12)
#define HAS_BLE                  (BLE_INTERFACE << 11)
#define HAS_WEB_UI               (WEB_INTERFACE << 10)
#define HAS_WEBSOCKET            (WEBSOCKET_INTERFACE << 9)
#define HAS_USB_VENDOR           (USB_VENDOR_INTERFACE << 8)
#define HAS_USB_HID              (USB_HID_INTERFACE << 7)
#define HAS_SERIAL               (SERIAL_INTERFACE << 6)
#define HAS_UPDI_SUPPORT         (UPDI_SUPPORT << 5)
#define HAS_CH5xx_UNLOCK         (CH5xx_UNLOCK << 3)
#define HAS_CH5xx_OPTIONS        (CH5xx_OPTIONS << 2)
#define HAS_CH5xx_EEPROM         (CH5xx_EEPROM << 1)
#define HAS_CH5xx_SUPPORT        (CH5xx_SUPPORT << 0)

#define CAPABILITIES HAS_CH5xx_SUPPORT | \
                     HAS_CH5xx_EEPROM  | \
                     HAS_CH5xx_OPTIONS | \
                     HAS_CH5xx_UNLOCK  | \
                     HAS_UPDI_SUPPORT  | \
                     HAS_MCO_FUNCTION  | \
                     HAS_WEBSOCKET     | \
                     HAS_SERIAL        | \
                     HAS_USB_HID

#define MAX_IN_TIMEOUT           1000
// This is a hacky thing, but if you are laaaaazzzyyyy and don't want to add a 10k
// resistor, youcan do this.  It glitches the line high very, very briefly.  
// Enable for when you don't have a 10k pull-up and are relying on the internal pull-up.
// WARNING: If you set this, you should set the drive current to 5mA.  This is 
// only useful / needed if you are using the built-in functions.
// Doesn't work on ESP32 with some chips like CH570
// #define R_GLITCH_HIGH

#endif
