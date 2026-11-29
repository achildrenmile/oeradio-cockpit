# 0006 – The broker can be relocated

- **Status:** Accepted
- **Date:** 2026-11-27

## Context
The homelab is connected via Starlink; fibre comes later. For the community, an outage at home is an outage of all devices.

## Decision
Devices only know the hostname `mqtt.oeradio.at`. Phase 1: broker and aggregator in the homelab behind the tunnel. Phase 2 (if needed): public broker on a small VPS behind Cloudflare, with the aggregator publishing to it via a Mosquitto bridge or also running on the VPS.

## Alternatives
- VPS right away: unnecessary cost during the beta

## Consequences
- The move is purely an infrastructure and DNS change; the firmware stays unchanged
- Retained messages on the VPS broker bridge outages at home (devices show data marked with its age)
