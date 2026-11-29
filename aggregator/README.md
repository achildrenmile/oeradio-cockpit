# Aggregator

The Python service `cockpit` publishes compact JSON via MQTT (retained, QoS 1) according to the
[topic contract](../docs/mqtt-topics.md), see also [ADR 0002](../docs/adr/0002-python-aggregator.md).
Sources: `solar`, `pota`, `dx`, `mesh`, `news` ([details](docs/sources.md)) and `demo` with made-up data.
Container, broker and deployment: [`deploy/`](../deploy/README.md).

## Running locally

Prerequisites: [`uv`](https://docs.astral.sh/uv/) and Docker.

```sh
# Terminal 1: broker without authentication, reachable only from your own machine
docker run --rm -p 127.0.0.1:1883:1883 eclipse-mosquitto:2 mosquitto -c /mosquitto-no-auth.conf

# Terminal 2: aggregator
cd aggregator
uv sync
COCKPIT_SOURCES=demo uv run python -m cockpit run

# Terminal 3: listen in (mosquitto_sub from the package mosquitto or mosquitto-clients)
mosquitto_sub -t 'oeradio/cockpit/#' -v
```

With real data (set your own callsign for `dx`):

```sh
COCKPIT_SOURCES=solar,pota,dx,news COCKPIT_DX_CALLSIGN=<callsign> uv run python -m cockpit run
```

On shutdown (Ctrl+C or SIGTERM) the service publishes `offline` to `…/status`.

## Configuration

| Variable | Default | Meaning |
|---|---|---|
| `COCKPIT_BROKER_HOST` | `localhost` | MQTT broker |
| `COCKPIT_BROKER_PORT` | `1883` | Port |
| `COCKPIT_BROKER_USER` | – | User |
| `COCKPIT_BROKER_PASSWORD` | – | Password (never into the repo) |
| `COCKPIT_BROKER_TLS` | `false` | TLS with the system certificates |
| `COCKPIT_TOPIC_PREFIX` | `oeradio/cockpit/v1` | Topic prefix |
| `COCKPIT_SOURCES` | `demo` | Active sources, comma-separated; `demo` fills the topics not listed |
| `COCKPIT_INTERVAL_SOLAR` | `3600` | Seconds |
| `COCKPIT_INTERVAL_POTA` | `90` | Seconds |
| `COCKPIT_INTERVAL_DX` | `15` | Seconds |
| `COCKPIT_INTERVAL_MESH` | `30` | Seconds |
| `COCKPIT_INTERVAL_NEWS` | `1800` | Seconds |
| `COCKPIT_INTERVAL_STATUS` | `30` | Seconds |
| `COCKPIT_HEALTH_FILE` | – (image: `/tmp/cockpit.health`) | Heartbeat for `python -m cockpit healthcheck` |
| `COCKPIT_MOTD` | – | Short message in the status (max. 80 characters) |
| `COCKPIT_LOG_LEVEL` | `INFO` | `DEBUG`, `INFO`, `WARNING`, `ERROR` |
| `COCKPIT_SOLAR_URL`, `COCKPIT_POTA_URL`, `COCKPIT_NEWS_URL` | see sources | Endpoints |
| `COCKPIT_POTA_EUROPE` | European programmes | POTA prefixes that are kept |
| `COCKPIT_POTA_NEIGHBOURS` | `DE,IT,SI,HU,CZ,SK,CH` | Order after Austria |
| `COCKPIT_DX_HOST` / `_PORT` | `dxspider.co.uk` / `7300` | DX cluster |
| `COCKPIT_DX_CALLSIGN` | – | Required for `dx` |
| `COCKPIT_MESH_HOST` / `_PORT` | – / `1883` | Observer broker, host is required for `mesh` |
| `COCKPIT_MESH_USER` / `_PASSWORD` / `_TLS` | – / – / `false` | Authentication (never into the repo) |
| `COCKPIT_MESH_TOPIC` | `meshcore/+/+/packets` | Packet topic |
| `COCKPIT_MESH_CHANNELS` | `public` | `public` and `#channel`, comma-separated |
| `COCKPIT_MESH_WINDOW_HOURS` | `24` | Window for "online" |

## Developing

```sh
uv run ruff check
uv run ruff format
uv run mypy --strict src
uv run pytest
uv run python -m cockpit schemas export   # after changes to the models
```

`schemas/v1/*.schema.json` is generated from `src/cockpit/models/` and checked in. CI checks for drift.
