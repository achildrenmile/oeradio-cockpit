# Build prompts

Prompts for Claude Code (or another coding agent) that build on each other. Each phase is
its own branch and PR; in between, you take a quick look and merge.

## Workflow

```
git switch -c phase/01-bootstrap
claude   # paste the contents of prompts/01-bootstrap.md
# → review, merge, next phase
```

Every prompt requires the agent to first read `CLAUDE.md`, `docs/architecture.md`,
`docs/mqtt-topics.md` and the ADRs. Each prompt says so explicitly.

## Order and dependencies

| # | Phase | depends on | can run in parallel with |
|---|---|---|---|
| 01 | Repo bootstrap and CI scaffolding | – | – |
| 02 | Aggregator core and schemas | 01 | 05 |
| 03 | Aggregator data sources | 02 | 05, 06 |
| 04 | Broker, container, deploy | 02 | 05, 06 |
| 05 | Firmware: board bring-up | 01 | 02–04 |
| 06 | Firmware: network, MQTT, settings | 05, 02 (schemas) | 03, 04 |
| 07 | Firmware: pages (UI) | 06 | 08 |
| 08 | Branding assets | 01 | 05–07 |
| 09 | Release, web flasher, OTA | 07, 04 | – |
| 10 | Hardening and beta | all | – |

Firmware (05–07) and aggregator (02–04) can run in parallel in two sessions. The
meeting point is the contract in `schemas/`.

## What you have to do yourself (not the agent)

- Create the GitHub repo `oeradio-cockpit` (public) and push
- Cloudflare: create the tunnel, point the hostname `mqtt.oeradio.at` at the tunnel service,
  WAF and rate limit rule, Access app for admin hostnames, Pages project for `flash.oeradio.at`
- Secrets in your GitOps repo (tunnel token, Mosquitto passwords, OTA signing key)
- Put the logo in vector form into `assets/source/` (phase 08)
- Plug in the T-Deck via USB and flash it. The agent can build, but it cannot look at your hardware.
