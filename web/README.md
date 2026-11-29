# Web flasher

Static page for `flash.oeradio.at`: flashes the firmware with
[ESP Web Tools](https://esphome.github.io/esp-web-tools/) (Apache-2.0) from Chrome or Edge.
The same page serves the update manifests for the devices (`ota/stable.json`, `ota/beta.json`).

| File | Contents |
|---|---|
| `static/` | Page, style, HTTP headers, `404.html` (without it, Pages serves the start page with 200 for anything unknown) |
| `package.json` | pinned versions of ESP Web Tools and `wrangler` |

Manifests, firmware files, logo and the flashing code (no CDN) are added at build time:

```sh
(cd web && npm ci)
mkdir -p releases   # one subfolder per release with its files, e.g. via "gh release download"
python3 tools/release/release.py site --releases releases --out web/site
python3 -m http.server -d web/site 8000   # http://localhost:8000
```

Publishing is done by the `flasher` workflow, see [`tools/release/`](../tools/release/README.md).
The logo and the name "oeradio.at" are identifying marks ([`LICENSE-ASSETS.md`](../LICENSE-ASSETS.md)).
