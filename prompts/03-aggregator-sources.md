# Phase 03 – Aggregator data sources

First read `CLAUDE.md`, `docs/mqtt-topics.md`, `aggregator/README.md` and the code from phase 02.

## Goal
Real data sources for solar, POTA, DX cluster, news and mesh, each robust, polite to the source and tested against recorded fixtures.

## General rules
- **Research the current endpoints and formats yourself** (web) instead of relying on memory. Document them in `aggregator/docs/sources.md` with a date.
- Per source: fixture files under `tests/fixtures/<source>/` (real example response, shortened), parser tests with `respx` or a fake stream
- `User-Agent: oeradio-cockpit/<version> (+https://oeradio.at)`, timeouts, backoff on errors, interval defaults from `docs/architecture.md`
- Each source can be enabled individually via configuration

## Sources
1. **solar** – hamqsl.com solar XML (N0NBH): SFI, SSN, A, K, X-ray, solar wind, HF band conditions day/night, VHF notes → model `Solar`. Parse XML with `defusedxml`.
2. **pota** – POTA spot API (active spots): filter to Europe by prefix list (configurable), sort Carinthia (`AT-KA`) first, then the rest of Austria (`AT`), then the configured neighbours (default `DE`, `IT`, `SI`, `HU`, `CZ`, `SK`, `CH`; POTA codes, `locationDesc` can contain several comma-separated locations), derive the band from the frequency (own band table `cockpit/bands.py`, IARU Region 1), truncate to `max`.
3. **dx** – DX cluster via Telnet (asyncio streams): host, port and login callsign configurable (default callsign from env, **not** in the code). Parse spot lines (`DX de …`), determine the mode heuristically from frequency and comment, DXCC name via a prefix table (check the table's license and note it in `sources.md`, e.g. cty.dat by AD1C), dedupe 5 min, bundling 15 s, automatic reconnect.
4. **news** – oeradio.at feed: URL configurable. RSS/Atom with `feedparser`, alternatively JSON. Max. 8 entries, title max. 90 characters.
5. **mesh** – MeshCore Observer: subscribe to the existing observer broker (host, topics and credentials configurable, separate client instance). Counts nodes and repeaters seen within a configurable window, and keeps the latest messages **only from public channels** (allowlist of channel names in the configuration). The observer's topic format is unknown at the start: build a swappable parser with an adapter interface and an adapter based on an example dump that Michael supplies. Until then, a fixture plus TODO and a clear error message in the logs.

## Acceptance criteria
- All tests green, parser coverage ≥ 90 %
- `COCKPIT_SOURCES=solar,pota,dx,news` locally against the real services: topics fill up, `status.ok` is correct
- `aggregator/docs/sources.md` describes each source (URL, format, interval, license/terms of use)

## Non-goals
No persistence and no database. State lives in memory and in the retained messages.
