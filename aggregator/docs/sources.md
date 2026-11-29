# Data sources

As of: 2026-11-27. All HTTP requests send `User-Agent: oeradio-cockpit/<version> (+https://oeradio.at)`,
have a 20 s timeout and, after errors, a growing interval (never shorter than the regular one).

## solar – N0NBH / hamqsl.com

- **URL:** `https://www.hamqsl.com/solarxml.php` (XML, read with `defusedxml`)
- **Interval:** 3600 s. The [page](https://www.hamqsl.com/solar.html) asks for at most hourly updates of the feeds.
- **Terms of use:** no formal license; attribution "HAMQSL.com" is appreciated. **Open:** the firmware should show it on the band page.
- If the solar flux is missing, nothing is published. Other missing values are left out of the message.

## pota – Parks on the Air

- **URL:** `https://api.pota.app/spot/activator` (JSON, list of active spots)
- **Interval:** 90 s
- **Terms of use:** no published API terms or limits found (docs.pota.app). The API is not officially documented and may change. Contact: help@parksontheair.com.
- Europe via the programme prefixes (`COCKPIT_POTA_EUROPE`), without Russia. Spots marked as invalid and frequencies outside the amateur bands are dropped.

## dx – DX cluster

- **Access:** Telnet, default `dxspider.co.uk:7300`. Login with a callsign (`COCKPIT_DX_CALLSIGN`, no default in the code).
- **Format:** lines `DX de <spotter>: <kHz> <DX> <comment> <HHMM>Z`
- **Behaviour:** deduplication per DX station and band for 5 min, publication every 15 s, spots older than 60 min are dropped, reconnect with backoff (5 s to 10 min) and after 10 min of silence.
- **Mode:** guessed from comment and frequency; in case of doubt `m` is missing.
- **Terms of use:** run by volunteers; only one connection, nothing is sent except the callsign.
- A second login with the same callsign can disconnect the first session. Use a dedicated SSID for continuous operation.

### DXCC table

`src/cockpit/data/cty.dat` by Jim Reisert, AD1C (<https://www.country-files.com/>), version `VER20261126`.
MIT-style license, see [`LICENSE-cty.txt`](../src/cockpit/data/LICENSE-cty.txt). To update: replace the file and record the version here.

## news – oeradio.at

- **URL:** `https://oeradio.at/feed/` (RSS 2.0, with `feedparser`; Atom also possible). A JSON feed is not supported.
- **Interval:** 1800 s, with `ETag`/`If-None-Match`
- **Terms of use:** own content; only title, date and link are published.

## mesh – MeshCore Observer

- **Access:** MQTT subscribe to the observer broker (`COCKPIT_MESH_*`), default topic `meshcore/+/+/packets`. Nothing is ever published there.
- **Format:** JSON in the style of `meshcore-packet-capture`. Derived from [meshfeed](https://github.com/achildrenmile/meshfeed) (Unlicense),
  **not yet checked against the running observer** (TODO). A different format only needs a new `ObserverAdapter`.
- **Privacy:** only `public` and hashtag channels from `COCKPIT_MESH_CHANNELS` are decrypted. Private keys cannot be configured, direct messages are not readable.
- **Counting:** nodes and repeaters with a verified advert within `COCKPIT_MESH_WINDOW_HOURS` (default 24). The state is held in memory and starts at zero after a restart.
- With an unknown format, `mesh_unknown_format` is logged once. Retained packets are ignored.
