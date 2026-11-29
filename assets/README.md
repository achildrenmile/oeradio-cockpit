# Assets

Sources and tools for the look of the firmware. The license is in
[`LICENSE-ASSETS.md`](../LICENSE-ASSETS.md), the origin of each file in
[`ATTRIBUTION.md`](ATTRIBUTION.md). Third-party fonts and icons keep their own license.

| Source | Generates (do not edit by hand) |
|---|---|
| `palette.json` | `firmware/main/ui/palette.h` |
| Inter (downloaded in the container) | `firmware/main/ui/fonts/` |
| Lucide (installed in the container) | `firmware/main/ui/assets/icons.h` |
| `source/oeradio-logo.png` | `firmware/main/ui/assets/brand_oeradio.h` (boot splash, status bar logo) |
| Natural Earth (downloaded in the container) | `firmware/main/ui/assets/worldmap.h`, `worldmap_wide.h` (480×240) |

## Rebuilding

```sh
assets/build.sh
```

Only Docker is needed. The first run builds the tool image from `tools/Dockerfile` (base image,
packages from npm and PyPI as well as downloads are version-pinned, downloads secured by checksum). The
generation itself runs without network access and produces identical files from identical sources.
The generated files are checked in, so a firmware build does not need the tools.

## Colours

`palette.json` lists the text/background pairs with their minimum contrast under `contrast`
(WCAG AA, 4.5:1). If a pair falls below the value, the build fails.

## Fonts

Sizes 12, 16, 24 and 48 px with ASCII, Latin-1 (umlauts, ß, °) and typographic punctuation.
The firmware shows other characters (e.g. emoji in mesh messages) as "?". The list is in
`tools/build_assets.py` and must match `calc_displayable()`.

48 px is the clock and contains only space, `-`, `:` and digits (saves about 80 KB of flash). If you
need that size for other text, extend `CLOCK_GLYPHS`.

## Your own branding

The name "oeradio.at" and the logo are identifying marks. Forks that distribute devices build with
`BRANDING=generic` (see [`firmware/README.md`](../firmware/README.md#branding)) or replace
`source/oeradio-logo.png` with their own graphic. The crop for the small logo (only the radio,
without the lettering) in `tools/build_assets.py` is tuned to the oeradio.at file.
