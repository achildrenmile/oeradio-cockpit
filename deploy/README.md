# Deploy

Reference for Mosquitto, aggregator and cloudflared. The production deployment lives in a private
GitOps repo that references this base. Background: ADR [0001](../docs/adr/0001-mqtt-over-wss-via-cloudflare-tunnel.md),
[0003](../docs/adr/0003-read-only-public-broker.md), [0006](../docs/adr/0006-relocatable-broker.md).

| Directory | Contents |
|---|---|
| `mosquitto/` | Broker configuration and ACLs |
| `base/` | Kustomize base (namespace `oeradio-cockpit`) |
| `compose/` | local test with demo data |
| `scripts/ws-smoke.py` | checks the device side of the broker |

## Local testing

```sh
docker compose -f deploy/compose/docker-compose.yml up -d --build
MQTT_WRITER_PASSWORD=local-test-only uv run deploy/scripts/ws-smoke.py ws://localhost:9001
docker compose -f deploy/compose/docker-compose.yml down -v
```

For tests with a T-Deck on the LAN, also open the port to the outside (read-only listener, demo data):

```sh
COCKPIT_WS_BIND=0.0.0.0 docker compose -f deploy/compose/docker-compose.yml up -d --build
```

On the device, enter `ws://<lan-ip>:9001` as the broker under Einstellungen → Erweitert (Settings → Advanced).

## Broker

| Listener | Access | Auth |
|---|---|---|
| 1883 | cluster-internal only, user `aggregator` writes | password file |
| 9001 (WebSocket) | devices, **read only** | anonymous (default) or user `device` |

Auth is bound per listener (`plugin_use`). The global options `password_file`/`acl_file`
would make the write login valid on the public listener too. Requires Mosquitto ≥ 2.1.

Device variant B (shared user): toggle the marked lines in `mosquitto.conf` and add
`device.passwd` to the secret `mosquitto-auth`.

Client IDs apply across all listeners. Anyone who knows an ID can disconnect that client. The aggregator
and the firmware therefore use IDs with a random part.

## Including it in the GitOps repo

```yaml
apiVersion: kustomize.config.k8s.io/v1beta1
kind: Kustomization
resources:
  - https://github.com/achildrenmile/oeradio-cockpit//deploy/base?ref=<commit-or-tag>
  - secrets.enc.yaml   # your own, encrypted secrets
images:
  - name: ghcr.io/achildrenmile/oeradio-cockpit-aggregator
    newTag: "<version>"   # the base defaults to "edge"
```

Enable additional sources by patch, e.g.:

```yaml
configMapGenerator:
  - name: aggregator-config
    behavior: merge
    literals:
      - COCKPIT_SOURCES=solar,pota,dx,news,mesh
```

`dx` needs `COCKPIT_DX_CALLSIGN`, `mesh` needs `COCKPIT_MESH_HOST` (see
[`aggregator/README.md`](../aggregator/README.md)). Without these values the aggregator does not start.

## Secrets

Templates in `base/secret-*.example.yaml`. They are deliberately not part of the Kustomization.

| Secret | Keys |
|---|---|
| `mosquitto-auth` | `internal.passwd` (and `device.passwd` for variant B), hashes from `mosquitto_passwd` |
| `aggregator-secrets` | `COCKPIT_BROKER_PASSWORD`, optionally DX and mesh values |
| `cloudflared-token` | `token` |

Store them encrypted with SOPS or as a Sealed Secret, never commit them in plain text.

## Cloudflare

1. Create a tunnel (Zero Trust → Networks → Tunnels) and put the token into the secret.
2. Public hostname `mqtt.oeradio.at` → service `http://mqtt-ws:9001`. The tunnel is remotely managed,
   so the ingress rule lives at Cloudflare and not in the repo.
3. Leave WebSockets enabled for the zone.
4. A WAF custom rule that blocks every path except `/mqtt` on the broker hostname, because Mosquitto
   accepts WebSocket upgrades on any path. Action: Block.

   ```
   (http.host eq "mqtt.oeradio.at" and http.request.uri.path ne "/mqtt")
   ```

5. A rate limiting rule per IP: 10 requests per 10 s, then Block for 10 s.

   ```
   (http.request.uri.path eq "/mqtt")
   ```

   The Free plan allows one such rule, it can only filter on the path, and only with 10 s periods.
   Counting lags, so a short burst gets through before blocking starts.
   Because it only matches the path, it applies to `/mqtt` on every hostname of the zone.
   Devices connect rarely, but all at once after edge reloads (reconnect with jitter).
6. Cloudflare Access **only** for admin hostnames, never for `mqtt.oeradio.at` (ADR 0003).

## Operation

- **Keepalive ≤ 60 s:** Cloudflare drops idle WebSockets after about 100 s.
- **Starlink/CGNAT:** not a problem, the tunnel only makes outbound connections.
- The NetworkPolicies only take effect if the CNI enforces them (k3s does by default).
- The broker has a PVC for retained messages. The aggregator is stateless and runs exactly once.
- Image: `ghcr.io/achildrenmile/oeradio-cockpit-aggregator` (`:edge` from `main`, versions from tags `aggregator-v*`).
