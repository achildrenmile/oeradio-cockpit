# Phase 06 – Firmware: network, MQTT, settings

First read `CLAUDE.md`, `docs/architecture.md`, `docs/mqtt-topics.md`, `schemas/v1/*.schema.json` and ADR 0001, 0003 and 0005.

## Goal
The T-Deck connects reliably to one of several Wi-Fi networks, gets the time via NTP, subscribes to
`wss://mqtt.oeradio.at` read-only and puts the parsed data into a thread-safe store.
Settings are made directly on the device using the keyboard.

## Tasks
1. `components/store/`
   - **Settings in NVS:** callsign, Maidenhead locator (6 characters, validated), time zone (POSIX TZ, default `CET-1CEST,M3.5.0,M10.5.0/3`), up to 5 Wi-Fi networks (SSID and password, priority), broker URI (default `wss://mqtt.oeradio.at/mqtt`, check the path against the deployment from phase 04), filters (bands, modes, country prefixes for POTA/DX), display brightness, alarm on/off
   - **Data store:** one struct per topic (derived from the schemas), mutex-protected, a version counter per topic so that the UI only redraws on changes
2. `components/net/wifi`: scan, connect to the best known network by RSSI and priority, automatic switching on connection loss (shack ↔ phone hotspot), events to the UI.
3. `components/net/time`: SNTP (`pool.ntp.org` and `at.pool.ntp.org`), time zone from the settings, "time valid" flag.
4. `components/net/mqtt`: `esp-mqtt` with `wss://`, `crt_bundle_attach = esp_crt_bundle_attach`, **keepalive 45 s**, client ID `oec-<mac-suffix>`, subscribe to `oeradio/cockpit/v1/#` (QoS 1). Own reconnect: exponential backoff 2 s → 5 min with **±30 % jitter**. Buffer 8 KB, discard and log messages > 8 KB.
5. JSON parsing with `cJSON` (IDF component) into the store structs. Ignore unknown fields, missing required fields → discard the message. Check `v`: if the version is higher than supported, show the note "Firmware-Update empfohlen" ("firmware update recommended").
6. Status model for the UI status bar: Wi-Fi (SSID, RSSI), MQTT (connected / reconnect in N s), server (`status.offline`), time valid, battery.
7. **Settings page (LVGL)**, operable with keyboard and trackball without requiring touch: callsign, locator, Wi-Fi list (scan, select, type password, delete), filters, brightness. Save to NVS.
   **First-start wizard:** callsign → locator → Wi-Fi, then switch to the clock page.
8. Unit tests for the JSON parsers on the host (Unity in the ESP-IDF Linux target or a separate CMake host test target) with the example payloads from `docs/mqtt-topics.md`.

## Acceptance criteria
- Parser host tests green in CI
- On hardware against `docker compose` from phase 04 (`ws://<lan-ip>:9001`): data arrives in the store (log output), Wi-Fi switching works, reconnect with jitter after a broker restart is visible in the log
- Against `wss://mqtt.oeradio.at` as soon as the tunnel is up: the connection stays stable for > 30 min (no drop after 100 s)

## Non-goals
No data pages (phase 07), no OTA (phase 09).
