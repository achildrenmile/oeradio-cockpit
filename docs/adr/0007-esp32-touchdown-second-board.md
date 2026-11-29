# 0007 – ESP32 TouchDown as a second board

- **Status:** Accepted
- **Date:** 2026-11-28

## Context
The firmware was written for the LilyGO T-Deck v1 (ESP32-S3, 8 MB PSRAM, 320×240, keyboard and
trackball). With the ESP32 TouchDown by Dustin Watts, a second device is to run: ESP32 without PSRAM,
4 MB flash, 480×320, touch only.

## Decision
One codebase, one build per board. The chip target selects the board: `esp32s3` is the T-Deck, `esp32` the
TouchDown.

- `components/board` offers both the same interface; the drivers are separate.
- Chip settings are in `sdkconfig.defaults.<target>`.
- Without a keyboard, the UI shows an on-screen keyboard.
- Without PSRAM (`UI_LOW_MEMORY`) only the visible page exists, and all pages share one
  data buffer.
- From 480 px width (`UI_WIDE`), larger fonts and separate dimensions apply; the world map is drawn
  from flash without a frame buffer.

## Alternatives
- Separate repo or fork: contract, parsers, networking and pages would have to be maintained twice.
- Board selection via Kconfig in addition to the target: only needed once a second board uses the same chip.
- The same layout as on the T-Deck, centred or in portrait: wastes the larger display.

## Consequences
- The UI has to make do with little memory. New pages must not rely on other
  pages existing at the same time. Memory is the bottleneck, also for later features such as OTA.
- While swiping, the neighbouring page on the TouchDown can be blank for a moment.
- An ESP32 with a different design would currently get the TouchDown drivers.
- CI builds both targets and the simulator in both display sizes.
- On real hardware, only the TouchDown is currently being tested. The T-Deck remains supported; its
  verification on the device is still open.
