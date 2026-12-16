#ifndef SETTINGS_H
#define SETTINGS_H

#include "nvs_flash.h"
#include "nvs.h"

extern nvs_handle_t storage;
extern uint8_t settings;

#define DEFAULT_SETTINGS 0x3 // Set Animation and UART on
#define SET_ANIMATION_SETTING(s) do{ settings &= !(1<<1); settings |= (!!s)<<1; } while(0)
#define SET_UART_SETTING(s) do{ settings &= !(1<<0); settings |= (!!s)<<0; } while(0)
#define GET_ANIMATION_SETTING (settings&0x2)
#define GET_UART_SETTING (settings&0x1)

#endif