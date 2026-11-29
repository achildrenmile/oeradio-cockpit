# Phase 05 – Firmware: board bring-up (T-Deck v1)

First read `CLAUDE.md`, `docs/architecture.md` and ADR 0004.

## Goal
An ESP-IDF project in `firmware/` that gets display, touch, keyboard, trackball,
backlight and battery voltage working on the LilyGO T-Deck v1 and shows a test page with LVGL 9.

## Important: verify the hardware
Take the pin assignment and the init sequences from the **official LilyGO repo** (`Xinyuan-LilyGO/T-Deck`,
especially `examples/*/utilities.h` and the keyboard and touch examples) and document the source with commit hash in
`firmware/docs/hardware.md`. In particular, check:
- Board power enable pin (must be set before all peripherals)
- Display controller (ST7789, SPI) including rotation and mirroring for 320×240 landscape, backlight pin
- Touch controller (GT911, I²C) and address, coordinate mapping to the rotation
- Keyboard: separate ESP32-C3 on I²C, delivers ASCII characters, check the I²C address, keyboard backlight control
- Trackball: 4 direction GPIOs (pulses) and click
- Battery ADC pin and voltage divider
- Shared SPI bus with SD card and radio (set the CS lines of unused devices high)

## Tasks
1. ESP-IDF 5.x project, target `esp32s3`, `sdkconfig.defaults` (octal PSRAM on, flash 16 MB, partition table with two OTA slots `ota_0`/`ota_1` + `nvs` + `otadata` + `spiffs`/`littlefs` for assets).
2. `idf_component.yml`: `lvgl/lvgl` 9.x, `espressif/esp_lvgl_port`, `espressif/esp_lcd_touch_gt911`.
3. `components/board/`: `board_init()`, display via `esp_lcd` + `esp_lvgl_port` (DMA, double buffer in PSRAM), touch as LVGL pointer, **keyboard as LVGL keypad indev**, **trackball as LVGL encoder indev** (interrupt-based counting with debouncing), backlight via LEDC (0–100 %), `board_battery_mv()` and percentage estimate.
4. `main/`: test page with text, touch coordinates, last key, trackball counters and battery voltage.
   One LVGL group so that trackball and keyboard can focus widgets.
5. CI: the firmware job from phase 01 now really builds (`idf.py build`) and uploads `build/*.bin` as an artifact.
6. `firmware/README.md`: install the toolchain, build, flash (`idf.py -p <port> flash monitor`), T-Deck boot mode (hold the trackball down while plugging in or resetting, verify).

## Acceptance criteria
- CI build green, binary size is documented in the README
- On real hardware (Michael tests): test page visible, touch coordinates match the rotation, keys show up, trackball counts, battery voltage plausible
- `firmware/docs/hardware.md` with pin table and source link

## Non-goals
No Wi-Fi and no MQTT (phase 06), no final UI (phase 07).
