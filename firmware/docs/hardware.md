# Hardware: LilyGO T-Deck v1

Source: [Xinyuan-LilyGO/T-Deck](https://github.com/Xinyuan-LilyGO/T-Deck), commit
[`9aac147`](https://github.com/Xinyuan-LilyGO/T-Deck/tree/9aac147a313975ad063594b3fe11e28a96d94936)
(9aac147a313975ad063594b3fe11e28a96d94936), read on 2026-11-27.
**Taken from the code, not yet verified on a device.**

## Pins

| Function | GPIO | Source |
|---|---|---|
| Peripheral power (`BOARD_POWERON`, set HIGH first) | 10 | `examples/UnitTest/utilities.h` |
| I²C SDA / SCL | 18 / 8 | `utilities.h` |
| SPI MOSI / MISO / SCK | 41 / 38 / 40 | `utilities.h` |
| Display CS / DC | 12 / 11 | `utilities.h` |
| Display reset | not wired | `lib/TFT_eSPI/User_Setups/Setup210_LilyGo_T_Deck.h` |
| Display backlight | 42 | `utilities.h` |
| SD card CS / radio CS (HIGH when unused) | 39 / 9 | `utilities.h` |
| Touch INT | 16 | `utilities.h` |
| Trackball right / up / left / down | 2 / 3 / 1 / 15 | `utilities.h`, directions from `UnitTest.ino` |
| Trackball click (also BOOT) | 0 | `utilities.h` |
| Battery ADC | 4 | `utilities.h` |

## Components

- **Display:** ST7789, 240×320, SPI at 40 MHz, used in landscape. `TFT_eSPI` with rotation 1 sets MADCTL `MX | MV`,
  colour order RGB and colour inversion on (`TFT_Drivers/ST7789_Init.h`, `ST7789_Rotation.h`).
- **Backlight:** **no PWM.** A driver with 16 levels that are selected by short low pulses
  (`setBrightness()` in `UnitTest.ino`). LOW for longer than 3 ms switches it off. Hence no LEDC.
- **Touch:** GT911, I²C address 0x5D or 0x14 (probed at startup). LilyGO: `setSwapXY(true)`,
  `setMirrorXY(false, true)`. `esp_lcd_touch` mirrors **before** swapping, hence `swap_xy` and `mirror_x` there.
- **Keyboard:** its own ESP32-C3, I²C address 0x55. A byte read is the character, 0 = nothing.
  Enter `0x0D`, Backspace `0x08`. Backlight: `0x01 <0–255>` (`examples/Keyboard_ESP32C3`, `Keyboard_T_Deck_Master`).
  Older keyboard firmware may not know the backlight command.
- **Battery:** ADC voltage × 2 (`analogReadMilliVolts(BOARD_BAT_ADC) * 2` in `UnitTest/ui.cpp`).
  The percentage display is a rough LiPo curve. On the USB cable, the charging voltage is measured.

## Boot mode

Press and hold the trackball centre and then plug in USB (README of the LilyGO repo, "Quick start").

# Hardware: ESP32 TouchDown

Second supported board ([ADR 0007](../../docs/adr/0007-esp32-touchdown-second-board.md)).
Source: [DustinWatts/esp32-touchdown](https://github.com/DustinWatts/esp32-touchdown), commit
[`a7ba56c`](https://github.com/DustinWatts/esp32-touchdown/tree/a7ba56cf3607a8628417bc593e9599291c3b2fdd)
(a7ba56cf3607a8628417bc593e9599291c3b2fdd), read on 2026-11-28.

The TouchDown is the only board tested on real hardware. Confirmed: picture, touch operation,
Wi-Fi, `wss://` connection, data pages with real data and memory usage. Still open: battery indicator,
piezo, SD card (both unused) and long-term operation.

ESP32-WROOM-32D (ESP32-D0WD), 4 MB flash, **no PSRAM**, USB via CP2102.

## Pins

| Function | GPIO | Source |
|---|---|---|
| I²C SDA / SCL (touch) | 21 / 22 | README |
| Touch INT | 27 | README, schematic |
| SPI MOSI / MISO / SCK | 23 / 19 / 18 | `Examples/TFT_eSPI Setup Example/User_Setup.h` |
| Display CS / DC / reset | 15 / 2 / 4 | README |
| Display backlight (via solder jumper) | 32 | README |
| SD card CS (HIGH when unused) | 25 | README |
| Piezo | 26 | README |
| Battery ADC (1:1 voltage divider) | 35 | README |

## Components

- **Display:** ILI9488, 320×480, used in landscape (480×320, corresponds to TFT_eSPI rotation 1). Over SPI only
  18-bit colour; `atanisoft/esp_lcd_ili9488` does the conversion. Its `mirror` function sets the
  MX bit on `false`, which is why `mirror_x` is set to `true`.
- **SPI clock:** 40 MHz. The manufacturer's example uses 27 MHz; go back to that if there are picture errors.
- **Touch:** FT6236 or FT6206, address 0x38 (`espressif/esp_lcd_touch_ft5x06`).
- **Backlight:** PWM (LEDC).
- **Battery:** ADC voltage × 2. On the USB cable, the charging voltage is measured.
- No keyboard, no trackball: the firmware shows an on-screen keyboard.

## Flashing

Via the USB-C socket, without a key combination (auto reset of the CP2102).
