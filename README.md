# ESP32 funprog - Programmer for WCH RiscV MCUs

This is a continuation of the work started by [cnlohr](https://github.com/cnlohr) in his [esp32s2-cookbook](https://github.com/cnlohr/esp32s2-cookbook/). He created a wonderful USB programmer board based on ESP32-S2, and for some time it was one of only two ways to program WCH RiscV chips in [ch32fun](https://gihtub.com/cnlohr/ch32fun/) using its programming tool - [minichlink](https://github.com/cnlohr/ch32fun/tree/master/minichlink/). But the relative expensiveness of the chip and not great availability of other ESP32-S2 based boards among people in the community made it logical to search for another hardware solutions for an affordable and potentially widely available programmer. This is how [funprog](https://github.com/cnlohr/ch32fun/tree/master/minichlink/funprog) project was created. A common programming protocol and logic that can be easily ported to virtually any modern MCU.

But since ESP32-S2 hardware was already there and it had more potential than what was implemented in the original firmware the challenge arose to make available additional functionality and make it work on as many ESP32 models as possible, so everyone who has even a good old ESP32-WROOM board, could convert it into a fully functional and fast programmer for use with ch32fun.

And here it is - available for all common ESP32 chips, supports UART, Websocket over WiFi and native USB (for S2 and S3) transports. Supports programming of all common RiscV chips produced by WCH.

## To use

Precompiled binaries for every tested version of ESP32 are located in [bin](./bin). Instructions for flashing them onto your board and information about default pinouts can be find in [bin/README.md](./bin/README.md).

You can also flash one of precompiled binaries directly from your browser (yes now even with Firefox) using [ESP Launchpad](https://espressif.github.io/esp-launchpad/?flashConfigURL=https://raw.githubusercontent.com/monte-monte/funprog_esp32/refs/heads/master/bin/esp_launchpad_config.toml).

- Connect SWDIO and SWCLK (if needed) pins to your target chip.
- Connect SWDIO with 10K resistor to either 3.3V or to pin designated as ``SWDIO_PU_PIN``.
- VCC Output control is on ``VDD3V3_EN_PIN``, but you can't source more than 40mA from a GPIO, you better use mosfet for this. If you don't need to control power rails from software, just connect your target to constant 3.3V.
- Optional Clock Synthesizer is available for ESP32-S2 on GPIO2 "Multi2" / "M0"
- ESP32-S2 and ESP32-S3 configured to use native USB port (USB-OTG), be sure to use it when connecting to your PC.
- Original ESP32 uses UART as main transport, and you need to mute the ROM bootloader output to be able to use it. Simply connect GPIO 15 to GND to do that.
- ESP32-C3 and C6 will use UART over USB JTAG port (not the actual UART), be sure to use it, when connecting to the host.
- For ESP32-C3 and C6 this firmware will automatically disable Boot ROM prints to USB JTAG by burning one-time EFUSE. Apparently this can't be reversed, so if you absolutely **NEED** this output, don't use this firmware, or compile your own version with alternative settings. Disabling Boot ROM printout on USB JTAG won't disable it on UART, so you still can get it if you need it.
- On ESP32-C2 this firmware will permanently disable Boot ROM print on UART, if you **NOT OK** with this, please build the firmware with an option to disable ROM print with GPIO8.

Now you need to use ``minichlink`` from [ch32fun](https://github.com/cnlohr/ch32fun/) repo. If you use a USB version (ESP32-S2 or ESP32-S3) it will autodetect a programmer when you run it, for example with ``minichlink -i``. To use it with ESP32 that use UART you need to point minchlink to a serial device your OS assigned to your board, like this: 

- ``minichlink -C funprog -c s:/dev/ttyUSB0`` on Linux
- ``minichlink -C funprog -c s:COM12`` on Windows
- ``minichlink -C funprog -c S:/dev/tty.usbserial-*`` on MacOS

To use it via network with a Websocket transport use this: ``minichlink -C funprog -c w:192.168.0.0`` (use an actual IP of your board), or ``minichlink -C funprog -c w:funprog.local`` to leverage the MDNS, or try ``minichlink -C funprogw`` to let it auto discover all funprogs on your network.

### Deguggin using USB

On EPS32-S2 and ESP32-S3 debug output and logs (if enabled) are routed to a custom USB terminal that works via HID.

- Set ``#define DEBUG_PRINT`` to ``1`` in ``funprog_config.h`` or select the debug option in menuconfig. Recompile and flash the programmer.
- Go to ``swadgeterm`` and do ``make``. Then run it, you will see messages in the terminal when the programmer is connected and running.

If you have trailing character that repeats continuously after the end of the last incoming print, change ``toprint = r - 2;`` to ``toprint = r - 3;`` in ``swadgeterm/swadgeterm.c``.

### Debugging using UART

ESP32 version without USB have debug output on UART. For ESP32 and ESP32-C2 it's ``UART1``, because main ``UART0`` is used for minichlink communications. On ESP32-C3 and ESP32-C6 debug prints (if enabled) can be found on default ``UART0``, JTAG serial is used for communication with minichlink. UART pins can be changed in menuconfig, but default 
pinout is noted in [bin/README.md](./bin/README.md).

## To build

This is the ESP32-S2 programmer for [ch32fun](https://github.com/cnlohr/ch32fun) built using [ESP-IDF](https://github.com/espressif/esp-idf.git) v5.2.5. It now supports all common RiscV chips made by WCH.

Edit config to set options like ``HW_VERSION``, ``ENABLE_RGB`` and ``USE_CDC_UART``. Hardware of the first revision has populated 6-pin leds, revision 2 uses smaller 4-pin footprint. ``USE_CDC_UART`` will enable UART on M0(DTR), M1(TX) and M2(RX) pins. ``DEBUG_PRINT`` will enable printing to [swagterm](./swadgeterm).

From inside this directory do:

``source /path/to/espidf_5.2.5/esp-idf/export.sh``,

``idf.py set-target`` with a name of your ESP32 chip for example ``esp32c3``,

``idf.py menuconfig`` and set options tha you like,

``idf.py build``,

``idf.flash``.

To flash ESP32-S2 and ESP32-S3 usin USB-OTG port first press and hold BOOT button on your board while plugging in a USB cable.

## Controlling RGB leds and UART

You can send commands via ``minichlink`` to control extended functions of this programmer:

- ``minichlink -X u0`` - Turn UART ON(1) or OFF(0)
- ``minichlink -X U1`` - same but also save the setting to flash
- ``minichlink -X a0`` - Turn RGB animation ON(1) or OFF(0)
- ``minichlink -X A1`` - same but also save the setting to flash
- ``minichlink -X l128`` - Set maximum brightness of the LEDs (1-255, 0 sets it to maximum)
- ``minichlink -X L0`` - same but makes setting persistent
- ``minichlink -X 128:128:128`` - Set all LEDs to R:G:B color (0-255). To set each LED separately send 9 values

## Websocket

Settings to improve performance:

- Setting ``TCP_NODELAY`` option for HTTP server's socket: ``setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &nodelay, sizeof(nodelay));`` - the most important setting, done in code.

These settings are set in IDF menuconfig:

- ``LWIP_TCP_RECVMBOX_SIZE``
- ``LWIP_IRAM_OPTIMIZATION``
- ``ESP_WIFI_IRAM_OPT``, ``ESP_WIFI_RX_IRAM_OPT``

### Connecting to WiFi

You can build a version with hardcoded WiFi credentials, but by default they are left blank. To connect a freshly programmed ESP32 to your network, you need to use this command ``minichlink -kX W:ssid:password``. By using ``W`` (capitl letter) argument, you instruct ESP32 to connect to a WiFi and save credentials in flash for subsequent use. If you want to connect only once and not save ssid and password use ``w`` option instead.

To disconnect from WiFi do ``minichlink -kX w``, to also erase the credentials from memory use ``minichlink -kX W`` command.

If you're using UART version, you need to add ``-C funprog -c s:/dev/ttyUSB0`` part to minichlink command, because it can't automatically detect serial port that ESP32 is attached to. So do ``minichlink -C funprog -c s:/dev/ttyUSB0 -kX W:ssid:password`` (put your actual path to a serial).

If your ssid/password contain spaces or other strange characters, type this part like this ``'W:strange ssid name:password'``. (Thanks Bogdan!)

### **Warning**

If you don't want your WiFi credentials to be saved in terminal's history, add a space before the minichlink command.
