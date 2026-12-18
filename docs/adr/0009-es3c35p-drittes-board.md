# 0009 – ES3C35P als drittes Board

- **Status:** Accepted
- **Datum:** 2026-12-17

## Kontext
Die Firmware soll auf dem LCDwiki bzw. Hosyond ES3C35P laufen (ESP32-S3, 8 MB PSRAM, 16 MB Flash,
480×320, nur Touch). ADR 0007 wählt das Board über das Chip-Ziel. `esp32s3` ist damit doppelt belegt.

## Entscheidung
- Für `esp32s3` wählt eine Kconfig-Option das Board, Vorgabe bleibt der T-Deck. Das Overlay
  `sdkconfig.es3c35p` setzt den ES3C35P.
- Die Oberfläche nutzt das vorhandene 480-Pixel-Layout und die Bildschirmtastatur.
- Updates über WLAN sind auf diesem Board abgeschaltet: Es gibt keine signierten Releases dafür.

## Alternativen
- Eigene Release-Variante mit Web-Flasher: braucht Signaturschlüssel und eigene Adresse, und der
  Flasher kann zwei ESP32-S3-Boards nicht unterscheiden.

## Konsequenzen
- T-Deck und TouchDown bauen unverändert.
- Der ES3C35P wird nur über USB aktualisiert.
