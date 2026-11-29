# Contributing

Thank you for your interest in oeradio-cockpit! The [Code of Conduct](CODE_OF_CONDUCT.md) applies.
Before your first contribution, read [`docs/architecture.md`](docs/architecture.md),
[`docs/mqtt-topics.md`](docs/mqtt-topics.md) and the [ADRs](docs/adr/).

## No secrets

This repo is **public**. Do not commit tokens, passwords, tunnel credentials, WiFi data or
private hostnames. Example files are named `*.example.*`. CI checks with gitleaks,
but that does not replace looking at the diff yourself. If something did get in: invalidate the
secret immediately, deleting it is not enough.

## Branching and pull requests

- `phase/NN-name` for the build phases from [`prompts/`](prompts/)
- `feat/name` for all other changes
- Changes reach `main` through a pull request. The Definition of Done is in the PR template.

## Commits

Small commits following [Conventional Commits](https://www.conventionalcommits.org/en/):
`feat:`, `fix:`, `docs:`, `test:`, `refactor:`, `ci:`, `chore:`.

## Language

Code, identifiers and code comments in English. Documentation, ADRs, READMEs and PR descriptions in
English. UI texts in German.

## Interface and decisions

- Whoever changes `schemas/` or `docs/mqtt-topics.md` adapts aggregator and firmware in the same PR
  and bumps the schema version for changes that are not backwards compatible.
- Architecture decisions are added as a new file under `docs/adr/`
  (template: [`0000-template.md`](docs/adr/0000-template.md)). Existing ADRs are superseded, not rewritten.

## Building locally

### Aggregator

```sh
cd aggregator
uv sync
uv run ruff check && uv run mypy --strict src && uv run pytest
```

Running it with a local broker: see [`aggregator/README.md`](aggregator/README.md).

### Firmware

See [`firmware/README.md`](firmware/README.md): `idf.py set-target esp32s3 && idf.py build` with ESP-IDF 5.5.
