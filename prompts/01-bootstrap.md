# Phase 01 – Repo bootstrap and CI scaffolding

First read `CLAUDE.md`, `README.md`, `docs/architecture.md`, `docs/mqtt-topics.md` and all files in `docs/adr/`.

## Goal
A clean, public monorepo skeleton in which all later phases have their place and
CI runs from the start.

## Tasks
1. Create directories with a short `README.md` per module: `aggregator/`, `firmware/`, `schemas/v1/`,
   `deploy/`, `assets/`, `web/`. Each README says in 3–5 sentences what goes there and which phase it is waiting for.
2. `CONTRIBUTING.md` (English): branching (`phase/*`, `feat/*`), Conventional Commits, how to build
   aggregator and firmware locally (placeholders that later phases fill in), a "no secrets" note.
3. `CODE_OF_CONDUCT.md` (Contributor Covenant 2.1, contact: placeholder `<kontakt@oeradio.at>` – mention in the PR that Michael has to confirm the address).
4. `SECURITY.md`: how to report security issues (GitHub Private Vulnerability Reporting).
5. `.github/`:
   - `ISSUE_TEMPLATE/` with bug (firmware version, device, page) and feature
   - `pull_request_template.md` with the Definition of Done from `CLAUDE.md`
   - `dependabot.yml` for `github-actions`, `pip` (path `aggregator/`)
   - Workflow `ci.yml` with jobs that skip cleanly when a module is empty (path filters):
     `aggregator` (uv, ruff, mypy, pytest), `firmware` (ESP-IDF build in the container `espressif/idf:release-v5.x`), `schemas` (drift check, placeholder for now)
   - Workflow `secret-scan.yml` with gitleaks on every push and PR
6. `.editorconfig` (UTF-8, LF, 4 spaces Python/C, 2 spaces YAML/JSON/MD)

## Acceptance criteria
- `git ls-files` shows the structure, all module READMEs are present
- CI is green in its (still empty) state
- gitleaks runs and finds nothing
- No license files changed

## Non-goals
No aggregator or firmware code in this phase.
