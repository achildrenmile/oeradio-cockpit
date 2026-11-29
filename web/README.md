# Web-Flasher

Statische Seite für `flash.oeradio.at`: flasht die Firmware mit
[ESP Web Tools](https://esphome.github.io/esp-web-tools/) (Apache-2.0) aus Chrome oder Edge.
Dieselbe Seite liefert die Update-Manifeste für die Geräte (`ota/stable.json`, `ota/beta.json`).

| Datei | Inhalt |
|---|---|
| `static/` | Seite, Stil, HTTP-Header, `404.html` (ohne sie liefert Pages für Unbekanntes die Startseite mit 200) |
| `package.json` | feste Versionen von ESP Web Tools und `wrangler` |

Manifeste, Firmware-Dateien, Logo und der Flash-Code (kein CDN) kommen beim Bauen dazu:

```sh
(cd web && npm ci)
mkdir -p releases   # je Release ein Unterordner mit dessen Dateien, z. B. per "gh release download"
python3 tools/release/release.py site --releases releases --out web/site
python3 -m http.server -d web/site 8000   # http://localhost:8000
```

Veröffentlicht wird vom Workflow `flasher`, siehe [`tools/release/`](../tools/release/README.md).
Das Logo und der Name „oeradio.at“ sind Kennzeichen ([`LICENSE-ASSETS.md`](../LICENSE-ASSETS.md)).
