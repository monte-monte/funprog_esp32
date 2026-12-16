```
esptool.py -p /dev/ttyACM0 -b 460800 --before=no-reset --after=hard-reset write_flash --flash-mode dio --flash_freq 80m --flash_size 4MB 0x1000 build/bootloader/bootloader.bin 0x10000 build/funprog_esp32s2_(version).bin 0x8000 build/partition_table/partition-table.bin
```
Or if you, like about half the programmers on this planet are struggling getting python to do the right thing, just use ESPUtil https://github.com/cpq/esputil