# Phase 08 – Branding assets

First read `CLAUDE.md` and `LICENSE-ASSETS.md`.

## Prerequisite
Michael puts the oeradio.at logo as a vector (SVG) and the website colours into `assets/source/`.
If that is missing, ask, and until then work with neutral placeholders (text "oeradio.at").

## Goal
All graphical building blocks for the firmware, built reproducibly from the sources.

## Tasks
1. `assets/palette.json`: primary, accent, background, text and warning colours from the oeradio.at website (dark theme for the shack, sufficient contrast on IPS, check WCAG AA for text). Generate `firmware/main/ui/palette.h` from it.
2. **Fonts:** a highly legible open-source typeface (e.g. Inter or Atkinson Hyperlegible, SIL OFL; put the license file next to it) in the sizes 12/16/24/48 px, with glyph range ASCII + Latin-1 (**umlauts, ß, °**) and a few symbols. Conversion with `lv_font_conv` as the script `assets/build.sh`, output to `firmware/main/ui/fonts/`.
3. **Icons:** page icons 24 px (clock, sun/band, tree/POTA, antenna/DX, mesh, newspaper, gear) plus status icons (Wi-Fi levels, cloud on/off, battery levels). Own SVGs or an icon set with a compatible license (note it in `assets/ATTRIBUTION.md`), converted to the LVGL image format.
4. **Boot splash** 320×240 and a small logo for the status bar. Build option `BRANDING=oeradio|generic` (Kconfig) so that forks can build without the oeradio.at logo.
5. **World map** for the greyline: public domain source (e.g. Natural Earth), rendered to 320×~160, 2–4 colours, in LVGL format.
6. `assets/README.md`: how to rebuild the assets and which license applies to what.

## Acceptance criteria
- `assets/build.sh` builds everything reproducibly (tools pinned in the script or in a container)
- Firmware builds with `BRANDING=oeradio` and with `BRANDING=generic`
- `assets/ATTRIBUTION.md` complete
