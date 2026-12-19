# ESP32 funprog

[Main README](https://github.com/monte-monte/funprog_esp32/)

## Flashing a precompiled binary

Each subfolder contains versions for chips that were tested with default settings. You can use [ESP Launchpad](https://espressif.github.io/esp-launchpad/?flashConfigURL=https://raw.githubusercontent.com/monte-monte/funprog_esp32/refs/heads/master/bin/esp_launchpad_config.toml) to write them to your board directly from your browser. Or you can use any of available desktop programs, like [ESPUtil](https://github.com/cpq/esputil) or esptool for example:

```
esptool.py --chip esp32 -b 460800 --before default_reset --after hard-reset write_flash --flash_mode dio --flash_size 4MB --flash_freq 80m 0x0 eso32/funprog_esp32.bin
```

## Default pinout and settings

|         |SWDIO|SWCLK|SWDIO pull-up|SWCLK pull-up|3.3V control|5V control|Status LED|RGB LED|Debug UART TX|
|:-:      |:-:  |:-:  |:-:          |:-:          |:-:         |:-:       |:-:       |:-:    |:-:          |
|ESP32    |IO27 |IO25 |IO26         |IO18         |IO22        |IO23      |IO15      |-      |IO22         |
|ESP32-S2 |IO6  |IO4  |IO9          |IO8          |IO11        |IO12      |-         |IO14   |IO43         |
|ESP32-S3 |IO6  |IO7  |IO9          |IO8          |IO11        |IO12      |IO15      |IO48   |IO43         |
|ESP32-C2 |IO3  |IO0  |IO4          |-            |-           |-         |-         |-      |IO8          |
|ESP32-C3 |IO10 |IO9  |IO8          |-            |-           |-         |-         |-      |IO21         |
|ESP32-C6 |IO10 |IO9  |IO8          |-            |-           |-         |-         |-      |IO16         |

### Configs

ESP32-C2 build uses 26MHz crystal option, to support ESP8684-WROOM-01C modules.
