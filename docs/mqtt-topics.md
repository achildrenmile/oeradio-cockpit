# MQTT topic contract v1

This contract is the interface between `aggregator/` and `firmware/`. The generated JSON Schemas in
`schemas/v1/` are authoritative. This document explains them.

## Conventions

- Prefix: `oeradio/cockpit/v1/`. A breaking change means `v2/` in parallel; `v1` keeps running until the devices have migrated.
- All data topics: **QoS 1, retained**
- Payload: UTF-8 JSON, compact (no indentation), **target < 4 KB per message** (firmware buffer 8 KB, hard limit)
- Required fields in every message:
  - `v` (int): schema version of the topic
  - `ts` (int): Unix seconds (UTC), when the aggregator created the message
  - `src_ts` (int, optional): timestamp of the source, if available
- Frequencies in **kHz** (int), times as Unix seconds, bands as strings (`"20m"`, `"2m"`, `"70cm"`)
- Lists are pre-sorted and truncated by the aggregator (see `max`)

## Optional fields and lengths

Optional fields are absent from the message; they are never sent as `null`. All fields not listed here
are required. The aggregator truncates texts that are too long and marks this with `…`.
Lengths count characters, not bytes.

| Topic | Optional fields | Limits |
|---|---|---|
| all | `src_ts` | |
| `status` | `motd`, `offline`; `agg` and `ok` are absent in the Last Will | `motd` 80 |
| `solar` | `ssn`, `a`, `k`, `xray`, `wind` | `bands` may be empty |
| `pota` | `park`, `loc`, `m`, `cmt` | `spots` 20, `park` 40, `cmt` 30 |
| `dx` | `m`, `cmt`, `dxcc` | `spots` 40, `cmt` 30 |
| `mesh` | – | `recent` 10, `top_repeaters` 5, `txt` 80 |
| `news` | – | `items` 8, `title` 90 |

If `pota` or `dx` would exceed the hard buffer of 8 KB, the last (lowest-priority) spots are
dropped. So `spots` can be shorter than `max` even when plenty of spots are available.

## Topics

### `oeradio/cockpit/v1/status`
```json
{"v":1,"ts":1764268800,"agg":"0.1.0","ok":{"solar":true,"pota":true,"dx":true,"mesh":false,"news":true},"motd":"Willkommen bei oeradio.at"}
```
`ok` always contains all five data sources; those not enabled are `false`.
`ok.<source>`: the last query of this source was successful and the data is not older than 3 × interval.
`motd`: optional short message (max. 80 characters), shown in the status bar or on the start page.
The aggregator also sets a **Last Will** `{"v":1,"ts":<connect-time>,"offline":true}` on this topic.

### `oeradio/cockpit/v1/solar`
```json
{"v":1,"ts":0,"src_ts":0,"sfi":142,"ssn":98,"a":8,"k":2,"xray":"B5.2","wind":412,
 "bands":[{"b":"80m-40m","day":"good","night":"good"},{"b":"30m-20m","day":"good","night":"fair"},
          {"b":"17m-15m","day":"fair","night":"poor"},{"b":"12m-10m","day":"poor","night":"poor"}],
 "vhf":{"aurora":false,"es_eu":"closed"}}
```
Conditions: `good | fair | poor`.

### `oeradio/cockpit/v1/pota`
```json
{"v":1,"ts":0,"max":20,"spots":[
 {"id":123,"t":1764268700,"act":"OE8YML/P","ref":"AT-0123","park":"Naturpark Dobratsch","loc":"AT-KA",
  "f":14285,"b":"20m","m":"SSB","sp":"OE8XYZ","cmt":"QRT 15z"}]}
```
The aggregator filters coarsely to Europe and sorts parks in Carinthia (`loc` contains `AT-KA`) first,
then the rest of Austria (`AT`), then `DE`, `IT`, `SI`, `HU`, `CZ`, `SK`, `CH`.
`ref` and `loc` use the POTA codes, not call sign prefixes or ISO codes
(Austria: `AT-…`, Carinthia: `AT-KA`). `loc` can contain several comma-separated codes.
Fine filtering (bands/modes) is done by the device.

### `oeradio/cockpit/v1/dx`
```json
{"v":1,"ts":0,"max":40,"spots":[
 {"t":1764268790,"dx":"VP8LP","f":14025,"b":"20m","m":"CW","de":"OE1ABC","cmt":"up 1","dxcc":"Falkland Is."}]}
```
The aggregator deduplicates (same DX/band within 5 min) and batches updates every 15 s.

### `oeradio/cockpit/v1/mesh`
```json
{"v":1,"ts":0,"nodes_online":37,"repeaters_online":9,
 "recent":[{"t":1764268600,"from":"OE8YML-Büro","ch":"Public","txt":"Test Dobratsch"}],
 "top_repeaters":[{"name":"Dobratsch","seen":1764268750}]}
```
`nodes_online` counts all nodes heard, including the repeaters (window: default 24 h). `recent.t` is the time of reception.
The aggregator truncates `recent.txt` to max. 80 characters. **Only public channels** appear, never direct messages.

### `oeradio/cockpit/v1/news`
```json
{"v":1,"ts":0,"items":[{"t":1764200000,"title":"POTA-Wochenende im Gailtal","url":"https://oeradio.at/…"}]}
```
Max. 8 entries, `title` max. 90 characters. The firmware shows the URL as a QR code.

## Firmware behaviour with missing data

| Situation | Display |
|---|---|
| `ts` older than 3 × interval | Page dimmed, note "Stand HH:MM UTC" (as of HH:MM UTC) |
| `status.offline == true` | Status bar: "Server offline" |
| no MQTT connection | Status bar: cloud icon crossed out, reconnect countdown |
