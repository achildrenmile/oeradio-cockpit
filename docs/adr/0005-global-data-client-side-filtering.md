# 0005 – Global data, filtering on the device

- **Status:** Accepted
- **Date:** 2026-11-27

## Context
Every ham wants to see different bands, modes and regions. Filtering could happen per device on the server (separate topics) or on the device.

## Decision
The aggregator publishes one global, pre-sorted and truncated data set per topic. The filters live in the device settings (NVS) and are applied in the firmware.

## Alternatives
- Topics per device or call sign: needs registration and server state and scales linearly with the number of devices

## Consequences
- No server state, no user management, one broker is enough for a great many devices
- Payloads must stay small (cf. `max` in `docs/mqtt-topics.md`)
