// ESP32 TouchDown pinout. Source: DustinWatts/esp32-touchdown (README, schematic and examples),
// see docs/hardware.md.
#pragma once

#define PIN_I2C_SDA 21
#define PIN_I2C_SCL 22

#define PIN_SPI_MOSI 23
#define PIN_SPI_MISO 19  // microSD only; the display is write only
#define PIN_SPI_SCK 18
#define PIN_TFT_CS 15
#define PIN_TFT_DC 2
#define PIN_TFT_RESET 4
#define PIN_TFT_BACKLIGHT 32  // through the solder jumper, PWM capable
#define PIN_SDCARD_CS 25      // shares the SPI bus

#define PIN_TOUCH_INT 27
#define TOUCH_I2C_ADDR 0x38

#define PIN_BUZZER 26
#define PIN_BATTERY_ADC 35
#define BATTERY_DIVIDER 2  // two 100k resistors
