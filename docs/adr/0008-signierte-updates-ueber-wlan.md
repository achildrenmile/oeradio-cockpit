# 0008 – Signierte Updates über WLAN

- **Status:** Accepted
- **Datum:** 2026-11-29

## Kontext
Geräte sollen sich nach dem ersten Flashen ohne Toolchain und ohne Kabel aktualisieren. Das Update-Ziel
ist öffentlich erreichbar, also darf ein übernommener Webserver oder ein verändertes Image keine fremde
Software auf die Geräte bringen. Ein misslungenes Update darf kein Gerät unbrauchbar machen. Der
TouchDown hat 4 MB Flash und kein PSRAM, Platz und Speicher sind knapp.

## Entscheidung
**Eigene Signatur über das App-Image, ECDSA P-256 mit SHA-256.**

- Je Kanal (`stable`, `beta`) liegt ein Manifest unter `https://flash.oeradio.at/ota/<kanal>.json` mit
  Version, Mindestversion, URL, Größe, SHA-256 und Signatur je Board.
- Signiert ist der Text `oeradio-cockpit-ota-1`, Board, Version, Mindestversion, Größe, SHA-256, je durch
  einen Zeilenumbruch getrennt. Damit lassen sich weder Board noch Version umetikettieren. Die URL ist
  nicht signiert, den Inhalt sichert der Hash.
- Das Gerät prüft die Signatur vor dem Download, lädt mit `esp_https_ota`, vergleicht Größe und Hash
  dessen, was im Flash steht, und schaltet erst dann um. Die Version im Image muss zum Manifest passen.
- Installiert wird nur eine **neuere** Version und nur nach Bestätigung am Gerät.
- Der private Schlüssel liegt als GitHub Secret `OTA_SIGNING_KEY`, der öffentliche in
  `firmware/components/ota/ota_pubkey.pem`. Der Release-Workflow baut nur Commits von `main` und bricht
  ab, wenn die beiden Schlüssel nicht zusammengehören.
- **Rollback** (`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`): Eine neue Firmware läuft auf Probe, bis WLAN
  und MQTT einmal verbunden waren. Startet das Gerät vorher neu (Absturz, Strom weg), kommt die alte
  zurück.

## Alternativen
- **Ed25519:** in mbedTLS 3.6 nicht enthalten, bräuchte eine zusätzliche Bibliothek im knappen Flash.
  ECDSA P-256 ist für TLS ohnehin im Build.
- **Secure Boot / Signaturprüfung von ESP-IDF:** brennt je nach Variante eFuses oder bindet an eine
  Chip-Revision. Bastler sollen ihr Gerät weiter selbst flashen können.
- **Nur HTTPS:** schützt den Transport, nicht vor einem übernommenen Webserver oder Konto bei Cloudflare.
- **Images als GitHub-Release-Downloads:** Weiterleitungen und fehlende CORS-Header für den Web-Flasher.

## Konsequenzen
- Geht der private Schlüssel verloren, kann kein Gerät mehr über WLAN aktualisiert werden (USB nötig).
  Wer ihn hat, kann allen Geräten Software schicken. Er gehört in das Secret und eine Offline-Sicherung.
- Forks brauchen einen eigenen Schlüssel und eine eigene Adresse (`CONFIG_COCKPIT_OTA_URL`). Ohne
  Schlüssel baut die Firmware, bietet aber keine Updates an.
- Bereits geflashte Geräte brauchen einmal USB, damit der Bootloader mit Rollback darauf kommt.
- Eine Version, die startet, aber keine Verbindung schafft, bleibt bis zum nächsten Neustart aktiv.
- Auf dem TouchDown pausiert MQTT während Prüfung und Download, weil der Speicher für zwei
  TLS-Verbindungen nicht sicher reicht.
- OTA belegt rund 50 KB Flash.
- Signaturschutz heißt nicht Geräteschutz: Wer das Gerät in der Hand hat, kann beliebig flashen.
