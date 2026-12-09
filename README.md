CustomPROM - EEPROM programmer using the Raspberry Pi Pico 
================================================================================
Raspberry Pi Pico EEPROM programmer for the SST39SF family of flash EEPROM. In the future more rom types may be added (files from TommyPROM are included but likely won't compile, have to translate over to the pico).

This is a fork / merging of [TommyPROM](https://github.com/TomNisbet/TommyPROM) and [Relic's fork of PicoProm](https://github.com/relic-se/picoprom). CustomPROM shares many features with both of these projects, some include:
- 1k + 16bit CRC XMODEM read/writing (only XMODEM implementation that worked for me with picocom)
- Reading binary images from the EEPROM
- Writing binary images to the EEPROM (verifies by reading right after write is performed)
- Menu with lots of debugging utils

This readme is a WIP, the readme's of the projects listed above might be very helpful while using this tool.


## Pinout
These are the default pinouts for programming SST39SF EEPROMS. These pinouts are defined/can be changed in `PromDevice.cpp`, `PromAddressDriver.cpp`, `PromDeviceSST39SF.cpp`.

| Pico pin | Pin/Function |    | Pico pin | Pin/Function |
| -------- | -----------  | -- | -------- |--------|
| GP0      |  WE          |    | GP13     | D2     |
| GP1      |  OE          |    | GP14     | D1     |
| GP2      |  SHIFT_CLK   |    | GP15     | D0     |
| GP3      |  SHIFT_DATA  |    | GP16     | D7     |
| GP4      |  A12         |    | GP17     | D6     |
| GP5      |  A7          |    | GP18     | D5     |
| GP6      |  A6          |    | GP19     | D4     |
| GP7      |  A5          |    | GP20     | D3     |
| GP8      |  A4          |    | GP21     | CE     |
| GP9      |  A3          |    | GP22     | A10    |
| GP10     |  A2          |    | GP26     | A11    |
| GP11     |  A1          |    | GP27     | A9     |
| GP12     |  A0          |    | GP28     | A8     |
