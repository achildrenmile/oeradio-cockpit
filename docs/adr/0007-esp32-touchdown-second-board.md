# 0007 – ESP32 TouchDown als zweites Board

- **Status:** Accepted
- **Datum:** 2026-11-28

## Kontext
Die Firmware war für den LilyGO T-Deck v1 geschrieben (ESP32-S3, 8 MB PSRAM, 320×240, Tastatur und
Trackball). Mit dem ESP32 TouchDown von Dustin Watts soll ein zweites Gerät laufen: ESP32 ohne PSRAM,
4 MB Flash, 480×320, nur Touch.

## Entscheidung
Eine Codebasis, ein Build je Board. Das Chip-Ziel wählt das Board: `esp32s3` ist der T-Deck, `esp32` der
TouchDown.

- `components/board` bietet beiden dieselbe Schnittstelle, die Treiber liegen getrennt.
- Chip-Einstellungen stehen in `sdkconfig.defaults.<ziel>`.
- Ohne Tastatur zeigt die UI eine Bildschirmtastatur.
- Ohne PSRAM (`UI_LOW_MEMORY`) existiert nur die sichtbare Seite, und alle Seiten teilen sich einen
  Datenpuffer.
- Ab 480 px Breite (`UI_WIDE`) gelten größere Schrift und eigene Maße; die Weltkarte wird ohne
  Bildpuffer aus dem Flash gezeichnet.

## Alternativen
- Eigenes Repo oder Fork: Vertrag, Parser, Netz und Seiten wären doppelt zu pflegen.
- Board-Auswahl per Kconfig zusätzlich zum Ziel: erst nötig, wenn ein zweites Board denselben Chip nutzt.
- Dasselbe Layout wie am T-Deck, zentriert oder hochkant: verschenkt das größere Display.

## Konsequenzen
- Die UI muss mit wenig Speicher auskommen. Neue Seiten dürfen sich nicht darauf verlassen, dass andere
  Seiten gleichzeitig existieren. Der Speicher ist der Engpass, auch für spätere Funktionen wie OTA.
- Beim Wischen kann die Nachbarseite auf dem TouchDown kurz leer sein.
- Ein ESP32 mit anderem Aufbau würde heute die TouchDown-Treiber bekommen.
- Die CI baut beide Ziele und den Simulator in beiden Displaygrößen.
- Auf echter Hardware wird derzeit nur der TouchDown getestet. Der T-Deck bleibt unterstützt, seine
  Prüfung am Gerät ist offen.
