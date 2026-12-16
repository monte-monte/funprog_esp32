#ifndef _PINDEFS_H
#define _PINDEFS_H

#define USE_MENUCONFIG 1

#if defined(USE_MENUCONFIG) && USE_MENUCONFIG
#include "sdkconfig.h"
#if CONFIG_FUNPROG_SWDIO_PIN>=0
#define SWIO_PIN        CONFIG_FUNPROG_SWDIO_PIN
#else
#error "You need to have SWDIO pin selected"
#endif
#if CONFIG_FUNPROG_SWCLK_PIN>=0
#define SWCLK_PIN       CONFIG_FUNPROG_SWCLK_PIN
#endif
#if CONFIG_FUNPROG_SWDIO_PU_PIN>=0
#define SWIO_PU_PIN     CONFIG_FUNPROG_SWDIO_PU_PIN
#endif
#if CONFIG_FUNPROG_SWCLK_PU_PIN>=0
#define SWCLK_PU_PIN    CONFIG_FUNPROG_SWCLK_PU_PIN
#endif
#if CONFIG_FUNPROG_VDD5V_EN_PIN>=0
#define VDD5V_EN_PIN    CONFIG_FUNPROG_VDD5V_EN_PIN
#endif
#if CONFIG_FUNPROG_VDD3V3_EN_PIN>=0
#define VDD3V3_EN_PIN   CONFIG_FUNPROG_VDD3V3_EN_PIN
#endif
#if CONFIG_FUNPROG_MULTI2_PIN>=0
#define MULTI2_PIN      CONFIG_FUNPROG_MULTI2_PIN
#endif
#if CONFIG_FUNPROG_MULTI1_PIN>=0
#define MULTI1_PIN      CONFIG_FUNPROG_MULTI1_PIN
#endif
#if CONFIG_FUNPROG_RGB_PIN
#define RGB_LED_PIN     CONFIG_FUNPROG_RGB_PIN
#endif

#if defined(CONFIG_FUNPROG_BOARD_CNLOHR)
#define BOARD_CNLOHR
#define HW_VERSION      1
#elif defined(CONFIG_FUNPROG_BOARD_CNLOHR_V2)
#define BOARD_CNLOHR
#define HW_VERSION      2
#endif

#else

// #define BOARD_CNLOHR
// #define BOARD_S2MINI
// #define BOARD_S3_WROOM
// #define BOARD_ESP32_WROOM
#define BOARD_ESP32C3

#if defined (BOARD_CNLOHR)
/**
 * Pin definitions for the original
 * programmer by CNLohr
*/
// Board revision. Important for RGB driver selection
#define HW_VERSION      2

#define SWIO_PIN        6
#define SWCLK_PIN       4
#define SWIO_PU_PIN     9
#define SWCLK_PU_PIN    8
#define VDD5V_EN_PIN    12
#define VDD3V3_EN_PIN   11
#define MULTI2_PIN      2
#define MULTI1_PIN      1
#define WSO_PIN         14
#define RGB_LED_PIN     14
#elif defined(BOARD_S2MINI)
/**
 * Pin definitions for the S2 MINI
 * board
*/
#define SWIO_PIN        6
#define SWCLK_PIN       8
#define SWIO_PU_PIN     7
#define SWCLK_PU_PIN    5
#define VDD5V_EN_PIN    12
#define VDD3V3_EN_PIN   11
#define MULTI2_PIN      2
#define MULTI1_PIN      1
#define LED_PIN         15 // - onboard LED
#elif defined(BOARD_CNLOHR_REV3)
#define SWIO_PIN        6
#define SWCLK_PIN       4
#define SWIO_PU_PIN     9
#define SWCLK_PU_PIN    8
#define VDD5V_EN_PIN    3
#define VDD3V3_EN_PIN   5
#define MULTI2_PIN      2
#define MULTI1_PIN      1
#define LED_PIN         15 // - onboard LED
#elif defined(BOARD_S3_WROOM)
#define SWIO_PIN        5
#define SWCLK_PIN       7
#define SWIO_PU_PIN     4
#define SWCLK_PU_PIN    6
#define VDD5V_EN_PIN    12
#define VDD3V3_EN_PIN   11
#define MULTI2_PIN      2
#define MULTI1_PIN      1
#define LED_PIN         15 // - onboard LED
#define RGB_LED_PIN     48
#elif defined(BOARD_ESP32_WROOM)
#define SWIO_PIN        27
#define SWCLK_PIN       25
#define SWIO_PU_PIN     26
#define SWCLK_PU_PIN    18
#define VDD5V_EN_PIN    22
#define VDD3V3_EN_PIN   23
#define LED_PIN         15 // - onboard LED
// #define RGB_LED_PIN     0
#elif defined(BOARD_ESP32C3)
#define SWIO_PIN        10
#define SWCLK_PIN       9
#define SWIO_PU_PIN     8
// #define SWCLK_PU_PIN    18
#define VDD5V_EN_PIN    5
#define VDD3V3_EN_PIN   7
// #define LED_PIN         15 // - onboard LED
// #define RGB_LED_PIN     0
#else
    #error("Please define board!")
#endif
#endif

#include "soc/io_mux_reg.h"

#define IO_MUX_REG(x) XIO_MUX_REG(x)
#define XIO_MUX_REG(x) IO_MUX_GPIO##x##_REG

#define GPIO_NUM(x) XGPIO_NUM(x)
#define XGPIO_NUM(x) GPIO_NUM_##x

#if defined(__XTENSA__)
#define GPIO_IN GPIO.in
#define GPIO_SET GPIO.out_w1ts
#define GPIO_CLEAR GPIO.out_w1tc
#define GPIO_ENABLE_SET GPIO.enable_w1ts
#define GPIO_ENABLE_CLEAR GPIO.enable_w1tc
#elif defined(__riscv)
#define GPIO_IN GPIO.in.val
#define GPIO_SET GPIO.out_w1ts.val
#define GPIO_CLEAR GPIO.out_w1tc.val
#define GPIO_ENABLE_SET GPIO.enable_w1ts.val
#define GPIO_ENABLE_CLEAR GPIO.enable_w1tc.val
#endif

#endif // _PINDEFS_H
