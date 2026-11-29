# Phase 02 – Aggregator core and schemas

First read `CLAUDE.md`, `docs/architecture.md`, `docs/mqtt-topics.md`, ADR 0002, 0003 and 0005.

## Goal
A runnable Python service `cockpit` (in `aggregator/`) with configuration, MQTT publisher,
status topic, data models for all topics and generated JSON Schemas. Real data sources only come in phase 03.
Here there is a `demo` source with fake data.

## Tasks
1. Set up the project with `uv`: `aggregator/pyproject.toml`, package `src/cockpit/`, Python 3.12.
   Dependencies: `aiomqtt`, `httpx`, `pydantic>=2`, `pydantic-settings`, `structlog`. Dev: `pytest`, `pytest-asyncio`, `ruff`, `mypy`, `respx`.
2. `cockpit/config.py`: `pydantic-settings`, prefix `COCKPIT_`. Broker host, port, user, password, TLS on/off,
   topic prefix (default `oeradio/cockpit/v1`), intervals per source, enabled sources, log level.
3. `cockpit/models/`: pydantic models exactly as in `docs/mqtt-topics.md` (`Status`, `Solar`, `Pota`, `Dx`, `Mesh`, `News`).
   Common base with `v`, `ts`, `src_ts`. Length limits (truncation of `txt`, `title`, `max`) in validators or helpers.
4. `cockpit/publisher.py`: one MQTT client for all sources, publishes **retained, QoS 1**, compact JSON
   (`model_dump_json(exclude_none=True)`), checks the payload size (warning > 4 KB, abort > 8 KB).
   Last will on `…/status` with `{"v":1,"ts":…,"offline":true}`. Reconnect with backoff.
5. `cockpit/sources/base.py`: abstract source (`name`, `interval`, `async fetch() -> Model`), runner with
   interval, error counting, backoff and timestamp of the last success. `cockpit/sources/demo.py` generates plausible fake data for all topics.
6. `cockpit/status.py`: publishes `Status` every 30 s with an `ok` map (success and age ≤ 3 × interval) and an optional `motd` from the configuration.
7. `cockpit/__main__.py`: `python -m cockpit run` starts all enabled sources, `python -m cockpit schemas export` writes
   JSON Schemas to `../schemas/v1/<topic>.schema.json`.
8. Generate and commit the schemas. Enable the schema drift check in `ci.yml` (export, then `git diff --exit-code schemas/`).
9. Tests: models (truncation, size limit), publisher (with a mocked client), status logic (ok/stale), runner backoff.
10. `aggregator/README.md`: running locally with `docker run eclipse-mosquitto` and `COCKPIT_SOURCES=demo`,
    watching with `mosquitto_sub -t 'oeradio/cockpit/#' -v`.

## Acceptance criteria
- `uv run ruff check`, `uv run mypy --strict src`, `uv run pytest` green
- With a local Mosquitto, all six topics appear retained with valid JSON
- `schemas/v1/*.schema.json` exists, the drift check in CI is green

## Non-goals
No real external requests (phase 03), no Dockerfile (phase 04).
