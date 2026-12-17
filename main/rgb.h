#ifndef RGB_H
#define RGB_H

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/timers.h"
#include "led_strip.h"
#include "funprog_config.h"
#include "pindefs.h"
#include "sdkconfig.h"

#if !defined(CONFIG_FUNPROG_RGB_RMT)
#define RGB_USE_SPI 1
#else
#define RGB_USE_RMT 1
#endif

#if RGB_USE_SPI && RGB_USE_RMT
#error "Select only one RGB LED driver"
#endif

#if !RGB_USE_SPI && !RGB_USE_RMT
#error "Select which RGB LED driver to use"
#endif

#if !defined(RGB_LED_TYPE) && HW_VERSION==1
#define RGB_LED_TYPE LED_MODEL_WS2816
#define RGB_LED_FORMAT LED_STRIP_COLOR_COMPONENT_FMT_GRB_16
#else
#define RGB_LED_TYPE LED_MODEL_WS2812
#define RGB_LED_FORMAT LED_STRIP_COLOR_COMPONENT_FMT_GRB
#endif

void led_anim_start();
void led_anim_stop();
void enable_animation(uint8_t enable);
void initLEDS(int pin, int n_leds);
void led_callback(TimerHandle_t timer);
void led_set_color(uint8_t led, uint32_t red, uint32_t green, uint32_t blue);
void led_set_color8(uint8_t led, uint8_t red, uint8_t green, uint8_t blue);
void leds_set_color(uint32_t red, uint32_t green, uint32_t blue);
void leds_set_color8(uint8_t red, uint8_t green, uint8_t blue);
void leds_set_max_brightness(uint8_t brightness);
uint32_t fire_ice(int ledno);

#endif
