/*
  ws2812.h - WS2812 (NeoPixel) LED control header file
  SPDX-License-Identifier: BSD-3-Clause
  SPDX-FileCopyrightText: 2026 Pascal JEAN aka epsilonrt
*/

#pragma once

#include <stdint.h>
#include <stdbool.h>

void ws2812_init (int pin);
void ws2812_set_color (uint8_t red, uint8_t green, uint8_t blue);
void ws2812_pulse_color (uint8_t red, uint8_t green, uint8_t blue);
void ws2812_set_idle_state (bool dtr_asserted);
