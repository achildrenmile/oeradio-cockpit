# Release

Werkzeuge für Releases und Web-Flasher. Hintergrund: [ADR 0008](../../docs/adr/0008-signierte-updates-ueber-wlan.md).

## Einmalig einrichten

0. **Schutz im Repository** (Settings): Environment `release`, nutzbar nur vom Branch `main` und von Tags
   `firmware-v*`; Regeln, die `main` vor Force-Push und Löschen und die Release-Tags vor Verschieben
   und Löschen schützen.

1. **Schlüssel erzeugen** (macht der Maintainer, braucht `openssl` und `gh`):

   ```sh
   tools/release/keygen.sh ~/oeradio-cockpit-ota.key
   ```

   Das legt das Secret `OTA_SIGNING_KEY` im Environment `release` an und schreibt den öffentlichen Schlüssel nach
   `firmware/components/ota/ota_pubkey.pem` (**committen**). Die Sicherung offline aufbewahren.
2. **Cloudflare Pages:** Projekt `oeradio-cockpit-flasher` anlegen (Direct Upload, Produktions-Branch
   `main`) und die Domain `flash.oeradio.at` zuordnen. Ein API-Token nur mit „Cloudflare Pages: Edit“
   erzeugen.

   ```sh
   gh secret set CLOUDFLARE_API_TOKEN --env release      # fragt nach dem Wert
   gh secret set CLOUDFLARE_ACCOUNT_ID --env release
   # nur bei anderem Projektnamen: gh variable set CLOUDFLARE_PAGES_PROJECT --body <name>
   ```

Ohne die Cloudflare-Secrets baut der Workflow `flasher` die Seite, veröffentlicht sie aber nicht.

## Release veröffentlichen

Version nach [SemVer](https://semver.org/lang/de/), Tag auf einem Commit von `main`:

```sh
git tag firmware-v0.1.0 && git push origin firmware-v0.1.0
```

- `firmware-vX.Y.Z` geht in den Kanal `stable` (und `beta`).
- `firmware-vX.Y.Z-beta.N` oder `-rc.N` ist ein Pre-Release und geht nur in `beta`.

Der Workflow `firmware-release` baut beide Boards, signiert, erstellt das GitHub-Release mit Changelog
aus den Conventional Commits und stößt `flasher` an. Je Board entstehen eine Datei für den Erstflash
(`oeradio-cockpit-<board>-vX.Y.Z.bin`, ab Adresse 0), das OTA-Image (`-app.bin`) und die Einzelteile
für den Web-Flasher; dazu `SHA256SUMS` und `release.json`.

`min_version` enthält die älteste Version, die sich über WLAN auf das nächste Release aktualisieren darf.
Ältere zeigen „bitte über USB flashen“. Anheben, wenn sich Partitionen oder Bootloader ändern;
`0.0.0` heißt: keine Einschränkung. Vorabversionen zählen als älter als ihr Release
(`0.1.0-beta.1` < `0.1.0`).

## Sicherheit

- Die Secrets liegen nur im Environment `release`. Workflows anderer Branches und Pull Requests aus
  Forks bekommen sie nicht.
- Actions und das ESP-IDF-Image sind auf Prüfsummen festgelegt. Zum Aktualisieren die neue Prüfsumme
  eintragen (`gh api repos/<action>/commits/<tag> -q .sha`).
- Das Cloudflare-Token sieht nur der Deploy-Schritt, npm läuft ohne Installationsskripte.
- Wer das GitHub-Konto des Maintainers übernimmt, kann trotzdem alles: Zwei-Faktor-Anmeldung nutzen.

## Tests

```sh
python3 -m unittest discover -s tools/release
```
