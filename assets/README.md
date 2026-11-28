# Assets

Quellen und Werkzeuge für das Erscheinungsbild der Firmware. Die Lizenz steht in
[`LICENSE-ASSETS.md`](../LICENSE-ASSETS.md), die Herkunft jeder Datei in
[`ATTRIBUTION.md`](ATTRIBUTION.md). Fonts und Icons von Dritten behalten ihre eigene Lizenz.

| Quelle | Erzeugt (nicht von Hand ändern) |
|---|---|
| `palette.json` | `firmware/main/ui/palette.h` |
| Inter (im Container geladen) | `firmware/main/ui/fonts/` |
| Lucide (im Container installiert) | `firmware/main/ui/assets/icons.h` |
| `source/oeradio-logo.png` | `firmware/main/ui/assets/brand_oeradio.h` (Boot-Splash, Logo der Statusleiste) |
| Natural Earth (im Container geladen) | `firmware/main/ui/assets/worldmap.h`, `worldmap_wide.h` (480×240) |

## Neu bauen

```sh
assets/build.sh
```

Braucht nur Docker. Der erste Lauf baut das Werkzeug-Image aus `tools/Dockerfile` (Basis-Image,
Pakete aus npm und PyPI sowie Downloads sind versioniert, Downloads per Prüfsumme gesichert). Die
Erzeugung selbst läuft ohne Netz und liefert bei gleichen Quellen identische Dateien.
Die erzeugten Dateien sind eingecheckt, ein Firmware-Build braucht die Werkzeuge also nicht.

## Farben

`palette.json` führt unter `contrast` die Text-Hintergrund-Paare mit ihrem Mindestkontrast
(WCAG AA, 4,5:1). Unterschreitet ein Paar den Wert, bricht der Build ab.

## Schriften

Größen 12, 16, 24 und 48 px mit ASCII, Latin-1 (Umlaute, ß, °) und typografischen Satzzeichen.
Andere Zeichen (z. B. Emoji in Mesh-Nachrichten) zeigt die Firmware als „?“. Die Liste steht in
`tools/build_assets.py` und muss zu `calc_displayable()` passen.

48 px ist die Uhr und enthält nur Leerzeichen, `-`, `:` und Ziffern (spart rund 80 KB Flash). Wer die
Größe für anderen Text braucht, erweitert `CLOCK_GLYPHS`.

## Eigenes Branding

Der Name „oeradio.at“ und das Logo sind Kennzeichen. Forks, die Geräte verteilen, bauen mit
`BRANDING=generic` (siehe [`firmware/README.md`](../firmware/README.md#branding)) oder ersetzen
`source/oeradio-logo.png` durch eigene Grafik. Der Ausschnitt für das kleine Logo (nur das Radio,
ohne Schriftzug) ist in `tools/build_assets.py` auf die oeradio.at-Datei abgestimmt.
