# 0004 – Firmware with ESP-IDF and LVGL 9

- **Status:** Accepted
- **Date:** 2026-11-27

## Context
The T-Deck v1 (ESP32-S3) is to get distributable, OTA-capable firmware with touch, keyboard and trackball. The options were ESPHome+LVGL, Arduino/PlatformIO and native ESP-IDF.

## Decision
Native ESP-IDF 5.x with `esp_lvgl_port` and LVGL 9, dependencies via the ESP Component Registry, CI via the official ESP-IDF containers or `espressif/esp-idf-ci-action`.

## Alternatives
- ESPHome: fast, but its own page logic, keyboard and trackball as well as the branding are laborious. Too inflexible for a community product.
- Arduino/PlatformIO: the official PlatformIO platform lags behind on Arduino core 3.x (fork required). WSS MQTT and OTA run on IDF components anyway.

## Consequences
- `esp-mqtt` (WSS), `esp_crt_bundle`, `esp_https_ota` and NVS are native building blocks
- Somewhat more boilerplate for hardware initialisation. Pins come from the LilyGO repo and must be verified.
