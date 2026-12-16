/*
  ws2812.c - WS2812 LED control for ESP32-based USB CDC-ACM to UART serial bridge

  SPDX-License-Identifier: BSD-3-Clause
  SPDX-FileCopyrightText: 2026 Pascal JEAN aka epsilonrt
*/
#include "ws2812.h"

// -----------------------------------------------------------------------------
#include <stdbool.h>
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/timers.h"
#include "led_strip.h"


static led_strip_handle_t led_strip;
static TimerHandle_t led_timer;
static uint8_t idle_red;
static uint8_t idle_green;
static uint8_t idle_blue;
static bool pulse_active;

// -----------------------------------------------------------------------------
// Set the WS2812 LED to the specified color
void ws2812_set_color (uint8_t red, uint8_t green, uint8_t blue) {
  if (!led_strip) {
    return;
  }
  ESP_ERROR_CHECK (led_strip_set_pixel (led_strip, 0, red, green, blue));
  ESP_ERROR_CHECK (led_strip_refresh (led_strip));
}

static void ws2812_apply_idle_color (void) {
  ws2812_set_color (idle_red, idle_green, idle_blue);
}

// -----------------------------------------------------------------------------
// Callback for LED reset timer
static void ws2812_timer_callback (TimerHandle_t xTimer) {
  (void) xTimer;
  pulse_active = false;
  ws2812_apply_idle_color ();
}

// -----------------------------------------------------------------------------
// Pulse the WS2812 LED to the specified color for a short time
void ws2812_pulse_color (uint8_t red, uint8_t green, uint8_t blue) {
  ws2812_set_color (red, green, blue);
  pulse_active = true;
  if (led_timer) {
    xTimerStop (led_timer, 0);
    xTimerChangePeriod (led_timer, pdMS_TO_TICKS (150), 0);
    xTimerStart (led_timer, 0);
  }
}

// -----------------------------------------------------------------------------
// Update idle color based on DTR state (blue when asserted, off otherwise)
void ws2812_set_idle_state (bool dtr_asserted) {
  idle_red = 0;
  idle_green = 0;
  idle_blue = dtr_asserted ? 48 : 0;
  pulse_active = false;
  if (led_timer) {
    xTimerStop (led_timer, 0);
  }
  ws2812_apply_idle_color ();
}

// -----------------------------------------------------------------------------
// Initialize the WS2812 LED
void ws2812_init (int pin) {
  const led_strip_config_t strip_config = {
    .strip_gpio_num = pin,
    .max_leds = 1,
    .led_model = LED_MODEL_WS2812,
    .flags.invert_out = false
  };
  const led_strip_rmt_config_t rmt_config = {
    .clk_src = RMT_CLK_SRC_DEFAULT,
    .resolution_hz = 10 * 1000 * 1000,
    .mem_block_symbols = 0,
    .flags.with_dma = false
  };
  ESP_ERROR_CHECK (led_strip_new_rmt_device (&strip_config, &rmt_config, &led_strip));
  idle_red = idle_green = idle_blue = 0;
  pulse_active = false;
  ws2812_set_color (0, 0, 0);
  led_timer = xTimerCreate ("led_reset", pdMS_TO_TICKS (150), pdFALSE, NULL, ws2812_timer_callback);
  assert (led_timer);
}
