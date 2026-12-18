// LCDwiki / Hosyond ES3C35P pinout (ESP32-S3R8, 3.5" 320x480 ST77922 QSPI).
// Source: github.com/jlmeredith/ES3C35P (docs/HARDWARE.md), see docs/hardware.md.
#pragma once

#define PIN_I2C_SDA 38  // touch, audio codec and expansion header share the bus
#define PIN_I2C_SCL 39

#define PIN_TFT_CS 10
#define PIN_TFT_CLK 12
#define PIN_TFT_D0 11
#define PIN_TFT_D1 13
#define PIN_TFT_D2 14
#define PIN_TFT_D3 9
#define PIN_TFT_BACKLIGHT 41  // active high, PWM capable
// The panel reset is tied to the chip enable pin: there is no GPIO for it.

#define PIN_TOUCH_RESET 48  // active low
#define TOUCH_I2C_ADDR 0x55

#define PIN_AMP_SHUTDOWN 1  // speaker amplifier, on when low

#define PIN_BATTERY_ADC 8
#define BATTERY_DIVIDER 2  // not confirmed for this board, see docs/hardware.md
