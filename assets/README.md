# Assets

Hier entstehen die Branding-Bausteine für die Firmware: Farbpalette, Fonts, Icons, Boot-Splash und Weltkarte.
Die Lizenz steht in [`LICENSE-ASSETS.md`](../LICENSE-ASSETS.md), Fonts von Dritten behalten ihre eigene Lizenz.
Der Inhalt folgt in [Phase 08](../prompts/08-branding.md). Vorhanden ist bisher die Landmaske der
Graulinien-Karte (Herkunft: [`ATTRIBUTION.md`](ATTRIBUTION.md)). Neu erzeugen:

```sh
curl -fLO https://raw.githubusercontent.com/nvkelso/natural-earth-vector/v5.1.2/geojson/ne_110m_land.geojson
python3 assets/tools/make_worldmap.py ne_110m_land.geojson firmware/main/ui/assets/worldmap.h
```
