# 0001 – MQTT over WebSocket (WSS) via Cloudflare Tunnel

- **Status:** Accepted
- **Date:** 2026-11-27

## Context
The devices are with community members on the internet. The homelab sits behind Starlink CGNAT (no inbound ports). Raw MQTT/TLS on 8883 can only be passed through Cloudflare with Spectrum (paid) or with cloudflared on the client. Neither is an option for an ESP32.

## Decision
Mosquitto offers a WebSocket listener that is published as `wss://mqtt.oeradio.at` through a Cloudflare Tunnel (cloudflared in k3s, outbound only). TLS terminates at the Cloudflare edge. The firmware uses `esp-mqtt` with WSS transport and `esp_crt_bundle`.

## Alternatives
- Port forwarding/DynDNS: impossible behind CGNAT, and also no DDoS protection
- Cloudflare Spectrum: paid
- Public MQTT hosting provider: dependency, cost, less control
- HTTP polling instead of MQTT: more load, no push updates

## Consequences
- Keepalive ≤ 60 s required (Cloudflare WebSocket idle timeout approx. 100 s)
- Reconnect with backoff and jitter is mandatory (edge reloads, Starlink dropouts)
- Certificate pinning is neither possible nor sensible (Cloudflare rotates certificates and CAs)
- Every message goes through the homelab's upload once per connected device. Not a concern with compact payloads.
