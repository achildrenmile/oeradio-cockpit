# Firmware

ESP-IDF-Firmware mit LVGL 9 (siehe [ADR 0004](../docs/adr/0004-esp-idf-lvgl-firmware.md)) für zwei Boards
([ADR 0007](../docs/adr/0007-esp32-touchdown-second-board.md)): LilyGO T-Deck v1 und
[ESP32 TouchDown](#esp32-touchdown).

> **Teststand:** Auf echter Hardware wird derzeit **nur der ESP32 TouchDown** getestet. Der **T-Deck ist
> noch offen** und muss selbst getestet werden ([Prüfliste](#prüfliste-am-gerät)), ebenso jede andere
> Hardware. Für den T-Deck sind bisher nur Build, Host-Tests und Simulator grün.
>
> Am TouchDown bestätigt: Bild, Bedienung per Touch, WLAN, Start, Speicherverbrauch, die verschlüsselte
> MQTT-Verbindung (`wss://`) und die Datenseiten mit echten Daten vom Broker.
> Updates über WLAN sind dort gegen einen Testserver im LAN geprüft: Update, Ablehnung eines veränderten
> Images und eines gefälschten Manifests, Rollback nach einer abstürzenden Version.
> **Noch nicht geprüft:** Updates über `flash.oeradio.at`, der Web-Flasher im Browser, die Bedienung der
> Update-Seite am Gerät, Akkuanzeige und Langzeitbetrieb.

Stand: alle sieben Seiten des MVP im Erscheinungsbild von oeradio.at (Assets: [`assets/`](../assets/README.md)).
[Screenshots](../docs/screenshots/README.md). Pins und Quellen: [`docs/hardware.md`](docs/hardware.md).

## Aufbau

| Verzeichnis | Inhalt |
|---|---|
| `components/board/` | Display, Touch, Tastatur, Trackball, Backlight, Akku |
| `components/store/` | Einstellungen (NVS), JSON-Parser, thread-sicherer Datenspeicher |
| `components/net/` | WLAN, SNTP, MQTT |
| `components/ota/` | Updates über WLAN: Manifest, Signatur, Rollback |
| `components/calc/` | Sonnenzeiten, Locator, Bänder, Datenalter, Filter |
| `main/ui/` | Theme, Statusleiste und Seiten, Texte in `strings_de.h` |
| `main/ui/fonts/`, `main/ui/assets/`, `main/ui/palette.h` | erzeugt durch `assets/build.sh` |
| `test_host/` | Tests der hardwarefreien Teile |
| `sim/` | UI-Simulator für den PC |

Binärgröße (Stand Phase 08): App ca. 1,63 MiB, belegt 41 % eines OTA-Slots (4 MiB).

## Bedienung

Sieben Seiten: Uhr, Band, POTA, DX, Mesh, News, Einstellungen.

| Aktion | Trackball | Tastatur | Touch |
|---|---|---|---|
| Seite wechseln | links/rechts | `1`–`7`, `s` für Einstellungen | wischen |
| Liste bzw. Text scrollen | hoch/runter | – | wischen |
| Detailansicht öffnen | Klick | Enter | Zeile antippen |
| Detailansicht schließen | Klick auf „Zurück“ | Backspace | „Zurück“ |

In Formularen bewegt der Trackball den Fokus, die Tastatur schreibt ins markierte Feld, Enter
bestätigt. Beim Helligkeitsregler: klicken, rollen, zum Verlassen lang drücken.

Beim ersten Start fragt ein Assistent Rufzeichen, Locator und WLAN ab. Die Filter (Bänder,
Betriebsarten, Rufzeichen-Präfixe) wirken auf POTA und DX; POTA-Spots aus Österreich sind
hervorgehoben. Der Alarm wird gespeichert, wirkt aber erst ab v0.2.

Daten, die älter als das Dreifache ihres Intervalls sind, erscheinen gedimmt mit „Stand HH:MM UTC“.
Zeichen ohne Glyphe (z. B. Emoji) erscheinen als „?“.

Die Statusleiste zeigt Logo und Rufzeichen, Seite, WLAN-Stärke, Server-Verbindung (Wolke, bei
Unterbrechung mit Countdown), UTC-Zeit und Akku. Der Strich darunter zeigt die Position unter den
sieben Seiten.

## Updates über WLAN

Das Gerät sucht kurz nach dem Start und dann alle 24 Stunden nach einer neueren Version. Gibt es eine,
steht „Update verfügbar“ (T-Deck: „Update da“) in der Statusleiste. Installiert wird erst nach
Bestätigung: Titel antippen oder Taste `u`, dann „Installieren“ bzw. noch einmal `u`. Die Seite ist auch
unter Einstellungen → Update erreichbar; dort wählt man zwischen stabilen und Beta-Versionen. Während
des Ladens den Strom nicht trennen.

Images sind signiert, und eine neue Version läuft auf Probe: Kommt sie nicht bis zur Server-Verbindung,
holt ein Neustart die alte zurück ([ADR 0008](../docs/adr/0008-signierte-updates-ueber-wlan.md)).

Die Version stammt aus dem Git-Tag `firmware-vX.Y.Z` (`git describe`) oder aus `-DPROJECT_VER=X.Y.Z`.
Builds ohne beides heißen `dev` und bieten sich nie ein Update an. Wer selbst baut und dabei eine
eigene Adresse oder einen eigenen Schlüssel braucht: `CONFIG_COCKPIT_OTA_URL` und
`components/ota/ota_pubkey.pem`. Releases: [`tools/release/`](../tools/release/README.md).

## Netz

- **Verschlüsselung:** offene Netze und Netze mit Passwort (WPA2/WPA3). Netze mit Benutzername und Passwort
  (WPA-Enterprise, z. B. Firma oder Uni) gehen nicht, das spart Flash.
- **WLAN:** bis zu 5 Netze. Gewählt wird nach Signalstärke und Reihenfolge der Liste (ein Platz weiter
  oben zählt wie 10 dB). Gewechselt wird erst bei Verbindungsverlust. Versteckte SSIDs werden nicht
  unterstützt. Ein Netz mit Passwort wird nie unverschlüsselt verbunden.
- **Zeit:** SNTP über `pool.ntp.org` und `at.pool.ntp.org`.
- **MQTT:** Default `wss://mqtt.oeradio.at/mqtt`, nur lesend, Keepalive 45 s. Reconnect mit
  Backoff 2 s bis 5 min und ±30 % Jitter. Nachrichten über 8 KB werden verworfen.
- **Client-ID:** `oec-<MAC-Ende>-<Zufall>`. Der Zufallsteil verhindert, dass Fremde die ID erraten
  und das Gerät trennen.

WLAN-Passwörter liegen **unverschlüsselt** im NVS. Wer das Gerät in der Hand hat, kann sie auslesen.
`idf.py erase-flash` löscht alle Einstellungen.

## Bauen

Mit installiertem [ESP-IDF 5.5](https://docs.espressif.com/projects/esp-idf/en/release-v5.5/esp32s3/get-started/):

```sh
cd firmware
idf.py set-target esp32s3
idf.py build
```

Ohne Installation mit Docker (Image ca. 12 GB; die Build-Dateien gehören danach `root`):

```sh
docker run --rm -v "$PWD:/project" -w /project espressif/idf:release-v5.5 idf.py set-target esp32s3 build
```

## ESP32 TouchDown

Eigenes Build-Verzeichnis, damit sich die beiden Ziele nicht in die Quere kommen:

```sh
idf.py -B build-touchdown -DIDF_TARGET=esp32 -DSDKCONFIG=build-touchdown/sdkconfig build
idf.py -B build-touchdown -p /dev/ttyUSB0 flash monitor
```

Wer die ursprüngliche Firmware des Geräts behalten will, sichert sie vorher
(`esptool.py -p /dev/ttyUSB0 read_flash 0 0x400000 sicherung.bin`). Die Sicherung kann WLAN-Daten
enthalten und gehört nicht ins Repo.

Unterschiede zum T-Deck:

- Bedienung nur per Touch: wischen, tippen, Bildschirmtastatur (Ziffern und Zeichen unter „1#“, ✓ bestätigt).
- Ohne PSRAM wird nur die sichtbare Seite aufgebaut; beim Wischen ist die nächste kurz leer.
- App ca. 1,5 MiB, belegt 80 % eines OTA-Slots (1,875 MiB). Viel Platz für Neues ist nicht.
- Im Betrieb waren mindestens ca. 55 KB RAM frei, auch beim TLS-Handshake.

Prüfliste: Bild und Farben, Touch trifft, Assistent bis zur Uhr, alle sieben Seiten, Daten vom Broker,
30 min ohne Neustart.

## ESP32-S3 ES3C35P (3,5 Zoll)

LCDwiki bzw. Hosyond ES3C35P, 480×320, nur Touch ([ADR 0009](../docs/adr/0009-es3c35p-drittes-board.md)).
Auf echter Hardware geprüft am 2026-12-17. Gleicher Chip wie der T-Deck, daher wählt ein Overlay das Board:

```sh
idf.py -B build-es3c35p -DIDF_TARGET=esp32s3 -DSDKCONFIG=build-es3c35p/sdkconfig \
  -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.es3c35p" build
idf.py -B build-es3c35p -p /dev/ttyACM0 flash monitor
```

Die CI baut dasselbe und legt ein einzelnes Image `firmware-es3c35p` ab (Adresse `0x0`).

- Nach dem ersten Flashen über eine andere Firmware einmal **ab- und wieder anstecken**: Der Reset des
  Displays hängt am Chip-Enable, ein Reset über USB erreicht ihn nicht.
- Bild steht auf dem Kopf: in `idf.py menuconfig` „Turn the picture by 180 degrees“ setzen.
- Keine Updates über WLAN. Nicht die Firmware von `flash.oeradio.at` aufspielen: Ein ESP32-S3 bekommt dort
  die T-Deck-Version.
- Lautsprecher, Mikrofon, RGB-LED und microSD werden nicht genutzt.

## Branding

Standard ist das Logo von oeradio.at. Ohne Logo (z. B. für Forks, siehe
[`LICENSE-ASSETS.md`](../LICENSE-ASSETS.md)) entweder in `idf.py menuconfig` unter
„oeradio-cockpit → Branding“ auf „generic“ stellen oder:

```sh
idf.py -B build-generic -DSDKCONFIG=build-generic/sdkconfig \
  -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.generic" build
```

Der Simulator nimmt dafür `-DBRANDING=generic`, für die 480×320-Displays `-DBOARD=touchdown` bzw. `-DBOARD=es3c35p`
(dann nur Screenshots, ohne Bedienprüfung).

## Tests

Host-Tests (Parser, Validierung, WLAN-Auswahl, Backoff; mit AddressSanitizer). Sie brauchen CMake
und cJSON aus ESP-IDF (`IDF_PATH`) oder `-DCJSON_DIR=…`:

```sh
cmake -S test_host -B /tmp/host && cmake --build /tmp/host && ctest --test-dir /tmp/host --output-on-failure
```

Die Beispiel-Payloads liest der Test direkt aus [`docs/mqtt-topics.md`](../docs/mqtt-topics.md).

## UI-Simulator

Baut die echten UI-Quellen gegen LVGL für den PC, bedient sie mit Tasten, Trackball und Touch,
prüft die Navigation und schreibt Screenshots. Hardware und Netz sind durch Attrappen ersetzt.
Er braucht `managed_components/` (nach `idf.py build`) und cJSON aus `IDF_PATH`:

```sh
cmake -S sim -B /tmp/sim && cmake --build /tmp/sim -j8
mkdir -p /tmp/shots && ASAN_OPTIONS=detect_leaks=0 /tmp/sim/sim sim/data /tmp/shots
python3 sim/screenshots.py /tmp/shots ../docs/screenshots
```

## Flashen

Ohne Toolchain geht es im Browser über den [Web-Flasher](https://flash.oeradio.at), sobald ein Release
veröffentlicht ist. Selbst gebaut:

1. T-Deck in den Boot-Modus bringen: **Trackball gedrückt halten und USB anstecken.**
2. Flashen und mitlesen (Port anpassen, unter Linux meist `/dev/ttyACM0`):

```sh
idf.py -p /dev/ttyACM0 flash monitor
```

Danach einmal die Reset-Taste drücken oder neu anstecken, falls das Gerät im Boot-Modus bleibt.

Mit den Binärdateien aus der CI (Artefakt `firmware`) und [`esptool`](https://github.com/espressif/esptool):

```sh
esptool.py --chip esp32s3 -p /dev/ttyACM0 write_flash --flash_mode dio --flash_size 16MB --flash_freq 80m \
  0x0 bootloader/bootloader.bin 0x8000 partition_table/partition-table.bin \
  0xf000 ota_data_initial.bin 0x20000 oeradio-cockpit.bin
```

## Prüfliste am Gerät

- [ ] Hardwaretest (im Assistenten oder unter Einstellungen) sichtbar, richtig herum, nicht gespiegelt, Farben plausibel (heller Text auf dunklem Grund, Akzent grün)
- [ ] Touch: Koordinaten oben links nahe 0,0, unten rechts nahe 319,239
- [ ] Tastatur: Zeichen erscheinen im Textfeld und bei „Taste“, Backspace löscht
- [ ] Trackball: jede Richtung zählt den richtigen Zähler, Klick zählt einmal pro Druck
- [ ] Trackball bewegt den Fokus zwischen Textfeld, Regler, Schalter und „Zurück“
- [ ] Helligkeitsregler dimmt stufenweise ohne Flackern oder Ausfall
- [ ] Schalter „Tastenlicht“ schaltet die Tastaturbeleuchtung
- [ ] Akkuspannung plausibel (ca. 3,5–4,2 V ohne USB)
- [ ] Keine Fehlermeldungen oder Neustarts im Monitor

### Netz und Einstellungen

Gegen den lokalen Broker testen: siehe [`deploy/README.md`](../deploy/README.md#lokal-testen).

- [ ] Assistent: Rufzeichen → Locator → WLAN → Uhr, nur mit Tastatur und Trackball
- [ ] Statusleiste zeigt WLAN-Stufe, Wolke, UTC-Zeit und Akku
- [ ] Monitor zeigt für jedes Topic eine Zeile `store: <topic>: …`
- [ ] Erstes WLAN abschalten: Gerät wechselt ins zweite gespeicherte Netz
- [ ] Broker neu starten: „reconnect in … ms“ mit wachsenden, gestreuten Abständen, danach wieder Daten
- [ ] Broker stoppen: Statusleiste zeigt Countdown; Aggregator stoppen: „Server offline“
- [ ] Einstellungen überstehen einen Neustart
- [ ] Keine Neustarts, keine Bildstörungen während WLAN und TLS aktiv sind
- [ ] Gegen `wss://mqtt.oeradio.at` (sobald der Tunnel steht): über 30 min stabil

### Seiten

- [ ] Alle sieben Seiten mit Demo-Daten, Wischen ohne sichtbares Ruckeln
- [ ] Komplett ohne Touch bedienbar; ein Trackball-Schubs blättert genau eine Seite
- [ ] Trackball hoch/runter scrollt Listen kontrolliert (Empfindlichkeit passend)
- [ ] Uhr-Seite: Zeiten und Tag-Nacht-Grenze plausibel
- [ ] Schrift in 12 px gut lesbar, Farben und gedimmte alte Daten auf dem IPS-Display unterscheidbar
- [ ] Boot-Splash ohne sichtbare Farbstufen oder Ränder um das Logo
- [ ] QR-Code der News lässt sich mit dem Handy scannen
- [ ] Antippen einer Zeile öffnet die richtige Detailansicht, Wischen öffnet nichts
- [ ] Nach 30 min Seitenwechseln keine Neustarts, freier Speicher stabil
