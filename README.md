# oeradio-cockpit

**A ham radio cockpit for the LilyGO T-Deck and the ESP32 TouchDown – branded for [oeradio.at](https://oeradio.at).**

A small shack display that sits next to the radio and shows at a glance what is going on:
band conditions, POTA spots, DX cluster, MeshCore activity in Carinthia, oeradio.at news and
UTC/grey line. A central aggregator prepares the data and distributes it via MQTT over
WebSocket (WSS) to all devices in the community.

> *In short:* A community ham radio dashboard for the LilyGO T-Deck and the ESP32 TouchDown (WiFi).
> A central Python aggregator publishes solar/band, POTA, DX cluster, MeshCore and news data
> as retained MQTT messages; devices subscribe read-only via MQTT-over-WSS through Cloudflare.

## Status

🚧 **Beta (0.1.0).** Only the ESP32 TouchDown is tested on real hardware, the T-Deck build is
untested. See [`docs/architecture.md`](docs/architecture.md) and the
build prompts under [`prompts/`](prompts/).

## Installation

No toolchain needed, right in the browser: [flash.oeradio.at](https://flash.oeradio.at) (Chrome or Edge, USB cable).
There are currently only beta versions. The device fetches later versions itself over WiFi once you
confirm; for betas this has to be switched on on the update page. Known problem with the TouchDown
under Linux: [`firmware/README.md`](firmware/README.md#flashing).

## Components

| Directory | Contents |
|---|---|
| `firmware/` | ESP-IDF firmware for T-Deck v1 and ESP32 TouchDown (LVGL 9, esp-mqtt over WSS) |
| `aggregator/` | Python service: fetches data sources, publishes JSON to MQTT |
| `schemas/` | Topic and message contract (JSON Schema, versioned) |
| `deploy/` | Kustomize base: Mosquitto, aggregator, cloudflared (reference for GitOps) |
| `assets/` | Branding: logo, fonts, icons (CC BY 4.0) |
| `web/` | Web flasher (ESP Web Tools) for `flash.oeradio.at` |
| `docs/` | Architecture, ADRs, topic documentation |

## Pages (MVP)

1. **Clock:** UTC and local time, grey line, sunrise and sunset (calculated offline)
2. **Band conditions:** SFI, K and A index, day/night band traffic lights
3. **POTA:** live spots, filter for OE and neighbouring countries, detail view
4. **DX cluster:** spots filtered by band and mode
5. **Mesh:** CarinthiaMesh activity via the oeradio.at MeshCore Observer
6. **News:** latest oeradio.at articles
7. **Settings:** callsign, locator, multiple WiFi networks, filters

## Hardware

- LilyGO **T-Deck v1** (ESP32-S3, 16 MB flash, 8 MB PSRAM, 2.8" 320×240 touch, keyboard, trackball)
- Alternatively **ESP32 TouchDown** (ESP32, 4 MB flash, 3.5" 480×320 touch)
- WiFi only, no LoRa required

**Test status:** At present **only the ESP32 TouchDown** is tested on real hardware. The T-Deck and
other hardware are **still open**: the build runs in CI, but whether everything works on the device
is something you have to test yourself. Feedback is welcome.

## Contributing

See [`CONTRIBUTING.md`](CONTRIBUTING.md). Please report security problems as described in [`SECURITY.md`](SECURITY.md).

## License

- Code: [MIT](LICENSE)
- Branding assets under `assets/` (logo, graphics): [CC BY 4.0](LICENSE-ASSETS.md)
- The logo and the name "oeradio.at" are identifying marks of oeradio.at. Forks, please use your own branding.

73 de OE8YML
