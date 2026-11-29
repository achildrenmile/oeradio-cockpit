# Phase 04 – Broker, container, deploy

First read `CLAUDE.md`, `docs/architecture.md` and ADR 0001, 0003 and 0006.

## Goal
A container image for the aggregator, a hardened Mosquitto configuration and a Kustomize base
that Michael's private GitOps repo (ArgoCD, k3s) can reference.

## Tasks
1. `aggregator/Dockerfile`: multi-stage with `uv`, runtime `python:3.12-slim`, non-root user, capable of a read-only root FS, health check via a file or a process check. Multi-arch (amd64, arm64).
2. Workflow `.github/workflows/aggregator-image.yml`: build and push to `ghcr.io/<owner>/oeradio-cockpit-aggregator` on tags `aggregator-v*`, plus `:edge` on `main`. SBOM and provenance enabled.
3. `deploy/mosquitto/mosquitto.conf`:
   - Listener `1883` (cluster-internal only), auth via password file, user `aggregator` with write permission
   - Listener `9001` with `protocol websockets` (target of the tunnel)
   - Devices: anonymous **or** a shared user `device` (prepare both, switchable by comment), ACL only `read oeradio/cockpit/#`
   - `persistence true` for retained messages, `max_connections`, `message_size_limit 8192`, `max_inflight_messages`, check `allow_zero_length_clientid false`
   - `deploy/mosquitto/acl.example` and `passwd.example` (structure only, no real hashes)
4. `deploy/base/` (Kustomize): namespace `oeradio-cockpit`, Mosquitto (StatefulSet with PVC, services `mqtt-internal:1883` and `mqtt-ws:9001`), aggregator (Deployment, ConfigMap for `COCKPIT_*`, Secret references), cloudflared (Deployment with 2 replicas, token from a Secret, ingress rule `mqtt.oeradio.at → http://mqtt-ws:9001`), NetworkPolicies (only cloudflared → 9001, only aggregator → 1883).
   All Secrets only as `*.example.yaml`, with a comment on how Michael creates them in his GitOps repo (SOPS/Sealed Secrets).
5. `deploy/README.md`: integration as a remote base into a GitOps repo, required Secrets, the Cloudflare side (tunnel hostname, WAF/rate limit recommendation, Access only for admin hostnames), a note on keepalive ≤ 60 s and Starlink/CGNAT (the tunnel is outbound only).
6. `deploy/compose/docker-compose.yml` for local tests: Mosquitto and aggregator (demo source), Mosquitto WS on `localhost:9001`.
7. Test script `deploy/scripts/ws-smoke.py`: connects via WSS or WS (parameter), subscribes to `oeradio/cockpit/#`, checks that all topics arrive retained within 5 s, and checks that publishing as a device is **rejected**.

## Acceptance criteria
- `docker compose up` locally → `ws-smoke.py ws://localhost:9001` green (reading ok, writing denied)
- `kustomize build deploy/base` runs without errors, `kubeconform` validates
- The image workflow builds successfully (without push in the PR)

## Non-goals
No production deployment and no real secrets. Michael does that in the GitOps repo.
