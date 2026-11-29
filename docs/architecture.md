# Architecture

## Overview

```
 Data sources                    Homelab (k3s, behind Starlink CGNAT)            Cloudflare            Community
 ─────────────                   ─────────────────────────────────────            ──────────            ─────────
 hamqsl.com (Solar) ─┐
 api.pota.app ───────┤          ┌────────────┐  MQTT 1883   ┌────────────┐
 DX cluster (Telnet) ┼─────────▶│ aggregator │─────────────▶│ mosquitto  │
 oeradio.at feed ────┤          └────────────┘   (internal, │            │ WS 9001  ┌────────────┐  outbound   ┌──────┐  wss://mqtt.oeradio.at  ┌─────────┐
 MeshCore Observer ──┘                            write)    │            │◀─────────│ cloudflared│────────────▶│ Edge │◀───────────────────────│ T-Deck  │ × n
   (MQTT bridge)                                            └────────────┘          └────────────┘   Tunnel    └──────┘   read-only, retained  └─────────┘
```

## Principles

1. **The device is dumb, the server is smart.** The device only parses compact JSON from a few topics.
   It needs no API keys and no XML or HTML parsing. New data sources do not require reflashing.
2. **Global data, local filters.** The aggregator publishes OE-relevant data for everyone. The firmware
   applies the per-device filters (bands, modes, countries). There is no user management on the server (ADR 0005).
3. **Retained first.** Every data topic is retained. A device has the current state immediately after boot
   or reconnect. Every message carries `ts` (creation time), and the firmware shows the age of the data.
4. **Basic functions work offline.** The firmware computes clock, greyline and sun times locally from locator and NTP time.
5. **The broker can move.** Devices only know `mqtt.oeradio.at`. Whether the broker runs in the homelab or
   on a VPS is a matter of configuration (ADR 0006).

## Network and security

| Path | Protection |
|---|---|
| Device → `wss://mqtt.oeradio.at` | TLS (Cloudflare edge), Cloudflare WAF and rate limiting, Mosquitto ACL **read-only** on `oeradio/cockpit/#` |
| Aggregator → Mosquitto | Cluster-internal (listener 1883, not in the tunnel), own user with write permission |
| Admin UIs (monitoring etc.) | Cloudflare Access (Zero Trust) with login |
| Firmware downloads `flash.oeradio.at` | Cloudflare Pages/R2, signed OTA images |

**Why no Access policy for devices?** A shared service token in public firmware is not a secret.
The security comes from "read only, public data only" and rate limiting.
Per-device credentials are an option for later (see ADR 0003).

### Cloudflare constraints
- WebSocket idle timeout approx. 100 s (not configurable) → MQTT keepalive **≤ 60 s**
- Edge reloads drop long-lived connections → reconnect with exponential backoff and **jitter**
- Starlink CGNAT: not a problem, because the tunnel only works outbound. Short dropouts are
  absorbed by reconnect and retained messages.

## Data flow per source (MVP)

| Source | Method | Interval | Topic |
|---|---|---|---|
| hamqsl.com solar XML | HTTP poll | 60 min | `oeradio/cockpit/v1/solar` |
| api.pota.app spots | HTTP poll | 90 s | `oeradio/cockpit/v1/pota` |
| DX cluster | Telnet stream, batched | 15 s | `oeradio/cockpit/v1/dx` |
| MeshCore observer | MQTT subscribe → aggregated | 30 s | `oeradio/cockpit/v1/mesh` |
| oeradio.at feed | HTTP poll (RSS/JSON) | 30 min | `oeradio/cockpit/v1/news` |
| Aggregator itself | – | 30 s | `oeradio/cockpit/v1/status` |

Details on fields and sizes: [`mqtt-topics.md`](mqtt-topics.md).

## Roadmap

- **v0.1 (MVP):** the pages above, single broker in the homelab, web flasher, signed OTA updates
  (currently in beta; T-Deck and ESP32 TouchDown)
- **v0.2:** alarms (new DXCC, POTA nearby) via the speaker
- **v0.3:** broker on a VPS, aggregator via bridge (ADR 0006)
- **later:** rig status via CAT over rigctld/flrig in the LAN, per-device credentials
