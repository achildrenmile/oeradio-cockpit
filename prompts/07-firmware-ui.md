# Phase 07 – Firmware: pages (UI)

First read `CLAUDE.md`, `docs/mqtt-topics.md` (section "Firmware behaviour with missing data"), the code from phases 05 and 06, and `assets/` (if phase 08 has already been merged, otherwise use placeholders).

## Goal
The seven MVP pages on 320×240, operable by touch swipe, trackball and keyboard, in the oeradio.at look.

## UI frame
- **Status bar** at the top (approx. 20 px): callsign, page name, Wi-Fi, MQTT, server, UTC clock, battery
- **Page switching:** horizontal swipe (`lv_tileview`), trackball left/right, keyboard `1`–`7` for direct selection, `s` for settings
- **Scrolling in lists:** trackball up/down, click opens the detail view, `Esc`/Backspace closes it
- **Theme:** central `ui/theme.c` with colours and fonts from `assets/`. Strings central in `ui/strings_de.h`
- **Data age:** every page shows data older than 3 × interval dimmed, with "Stand HH:MM UTC" ("as of HH:MM UTC")
- **Redraw only on change** of the store version counter; an LVGL timer checks twice per second

## Pages
1. **Clock:** UTC large, local time below, date, locator. Sunrise and sunset for the locator computed locally (NOAA algorithm, own small C function with host test). Greyline as a simplified world map (pre-rendered, small bitmap from `assets/`, day/night overlay computed, own location marked).
2. **Band:** SFI, K and A large with colour coding (K ≥ 5 red), day/night band table as a traffic light, X-ray and solar wind small.
3. **POTA:** list (callsign, reference, frequency, mode, age in minutes), filters from the settings, detail view with park name, region, comment and spotter. OE spots highlighted.
4. **DX:** list (DX, frequency, mode, DXCC, age), filters, detail view with comment and spotter.
5. **Mesh:** nodes and repeaters online large, latest public messages, top repeaters.
6. **News:** list of titles, detail view with a **QR code** of the URL (`lv_qrcode`).
7. **Settings:** from phase 06, integrated into the frame.

In addition: **boot splash** (logo from `assets/`, version, "73 de <callsign>", approx. 1.5 s or until Wi-Fi is up).

## Quality
- Memory: LVGL heap in PSRAM, no per-frame allocations in the render path
- Smoothness: swipe without visible stutter, otherwise reduce animations
- Host tests for the calculation functions (sun times, locator → lat/lon, band assignment from kHz, age formatting)
- Screenshots of all pages via LVGL snapshot by serial command or from the LVGL PC simulator (SDL) into `docs/screenshots/`

## Acceptance criteria
- All pages usable with demo data from the compose environment, the screenshots are in the repo
- Fully operable without touch (trackball and keyboard)
- CI green including host tests
