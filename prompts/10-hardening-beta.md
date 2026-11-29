# Phase 10 – Hardening and beta

First read all documents in `docs/` and get an overview of the entire code.

## Goal
The v0.1.0 beta is ready for the first 10–20 OMs.

## Tasks
1. **Review pass** over the whole repo: secrets (gitleaks, manual), license headers and attributions complete, dead TODOs, consistency of schema, docs and code.
2. **Broker load test:** script that connects 200 simulated WSS clients (asyncio) against the compose environment, and measurement of CPU, RAM and bandwidth. Result in `docs/capacity.md`, with a projection for the upload over Starlink.
3. **Firmware robustness:** 24 h endurance run checklist (log the heap trend, no leaks), behaviour on Wi-Fi loss, broker gone, Cloudflare drop and DNS errors. Watchdog active.
4. **Aggregator robustness:** simulate the failure of each individual source (tests), `status.ok` is correct, the other sources keep running.
5. **User docs:** `docs/user-guide.md` in English, short and with screenshots: flashing, first start, operation, filters, error symptoms. As the basis for an article on oeradio.at.
6. **Privacy notice** `docs/privacy.md`: what data the device sends (only the MQTT connection, client ID from the MAC suffix, no telemetry), what the server logs.
7. Prepare release `v0.1.0-beta.1` (changelog, release notes). **Do not tag it yourself**, ask Michael instead.

## Acceptance criteria
- All checklists ticked off, load test result documented
- User guide and privacy document present
- Open points written up as GitHub issues (list in the PR)
