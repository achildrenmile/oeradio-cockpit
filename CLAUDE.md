# CLAUDE.md – Working rules for agents in this repo

This repo is **public**. Everything that lands here is visible to the world.

## Principles

- **The contract comes first.** `schemas/` and `docs/mqtt-topics.md` are the interface between
  aggregator and firmware. Whoever changes them changes both sides in the same PR and increments the
  schema version if the change is not backwards compatible.
- **Decisions as ADRs.** Architecture decisions go into `docs/adr/` as a new file
  (see `0000-template.md` for the format). Existing ADRs are not rewritten, but replaced by
  new ones (`Status: Superseded by NNNN`).
- **No secrets.** No tokens, passwords, tunnel credentials, Wi-Fi data or private
  hostnames in the repo. Examples are named `*.example.*`. Check before every commit.
- **Small and testable.** Small commits with Conventional Commits (`feat:`, `fix:`, `docs:` …).
  Every phase in `prompts/` ends with a green build or green tests.
- **Language.** Code, identifiers, code comments, documentation, ADRs, README files and PR
  descriptions are in English. UI texts are German (UI texts kept central so they can be
  translated later).

## Components

### aggregator/ (Python)
- Python 3.12, `uv` for dependencies, `ruff` (lint + format), `pytest`, `mypy --strict`
- asyncio architecture: one task per data source, shared MQTT publisher
- `pydantic` v2 for message models. The JSON Schemas in `schemas/` are generated from the models
  (`uv run python -m cockpit.schemas export`) and checked in. CI checks for drift.
- All source URLs, intervals and filters are configurable (env variables with the prefix `COCKPIT_`)
- Go easy on external services: respect intervals, `User-Agent: oeradio-cockpit/<version> (+https://oeradio.at)`,
  backoff on errors, no parallel duplicate requests

### firmware/ (ESP-IDF)
- ESP-IDF 5.x, target `esp32s3`, LVGL 9 via `esp_lvgl_port` (ESP Component Registry)
- MQTT exclusively via `esp-mqtt` with `wss://` and `esp_crt_bundle` (no certificate pinning)
- **Always verify** T-Deck pins and hardware init **against the official LilyGO repo**
  (`Xinyuan-LilyGO/T-Deck`, `examples/*/utilities.h`), do not guess
- Display 320×240: large digits, little text per page, all strings UTF-8 including umlauts
- Component structure: `components/board`, `components/net`, `components/store`, `main/ui/pages/*`

### deploy/
- Kustomize base as a **reference**. The production deployment runs in the private GitOps repo, which
  references this base. Secrets only as `*.example.yaml`.

## Definition of Done (every phase)
1. Build and tests green locally and in CI
2. Docs updated (module README, ADR and topic docs where applicable)
3. No secrets in the diff
4. Short summary in the PR: what, why, how it was tested
