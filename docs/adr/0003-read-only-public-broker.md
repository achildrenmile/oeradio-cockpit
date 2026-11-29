# 0003 – Public broker is read-only, no access gate for devices

- **Status:** Accepted
- **Date:** 2026-11-27

## Context
Cloudflare Zero Trust (Access) can protect hostnames. For that, community devices would have to carry a shared service token in the public firmware.

## Decision
The device hostname gets no Access policy. Mosquitto only allows devices to `read oeradio/cockpit/#` (anonymously or with a shared read-only user). Only the aggregator may write, through a cluster-internal listener that is not in the tunnel. In front of it are Cloudflare WAF and rate limiting as well as `max_connections` in Mosquitto. Admin interfaces are behind Access with login.

## Alternatives
- Shared service token: no real protection, because it can be read out publicly, but additional complexity
- Per-device credentials from day 1: needs a registration process and user management, too much for the MVP

## Consequences
- Only public data is distributed. No direct messages, no personal data beyond the call signs in the spots.
- Option for later: registration via oeradio.at that issues individually revocable credentials per device (`mosquitto-go-auth` or similar)
