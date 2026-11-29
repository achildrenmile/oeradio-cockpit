# Release

Tools for releases and the web flasher. Background: [ADR 0008](../../docs/adr/0008-signed-ota-updates.md).

## One-time setup

0. **Protection in the repository** (Settings): environment `release`, usable only from the `main` branch and from
   tags `firmware-v*`; rules that protect `main` against force push and deletion, and the release tags against
   being moved and deleted.

1. **Generate the key** (done by the maintainer, needs `openssl` and `gh`):

   ```sh
   tools/release/keygen.sh ~/oeradio-cockpit-ota.key
   ```

   This creates the secret `OTA_SIGNING_KEY` in the environment `release` and writes the public key to
   `firmware/components/ota/ota_pubkey.pem` (**commit it**). Keep the backup offline.
2. **Cloudflare Pages:** create the project `oeradio-cockpit-flasher` (Direct Upload, production branch
   `main`) and assign the domain `flash.oeradio.at`. Create an API token with only "Cloudflare Pages: Edit".

   ```sh
   gh secret set CLOUDFLARE_API_TOKEN --env release      # prompts for the value
   gh secret set CLOUDFLARE_ACCOUNT_ID --env release
   # only for a different project name: gh variable set CLOUDFLARE_PAGES_PROJECT --body <name>
   ```

Without the Cloudflare secrets, the `flasher` workflow builds the page but does not publish it.

## Publishing a release

Version according to [SemVer](https://semver.org/), tag on a commit of `main`:

```sh
git tag firmware-v0.1.0 && git push origin firmware-v0.1.0
```

- `firmware-vX.Y.Z` goes into the `stable` channel (and `beta`).
- `firmware-vX.Y.Z-beta.N` or `-rc.N` is a pre-release and goes into `beta` only.

The `firmware-release` workflow builds both boards, signs, creates the GitHub release with a changelog
from the Conventional Commits and triggers `flasher`. For each board it produces a file for the first flash
(`oeradio-cockpit-<board>-vX.Y.Z.bin`, from address 0), the OTA image (`-app.bin`) and the individual parts
for the web flasher; plus `SHA256SUMS` and `release.json`.

`min_version` contains the oldest version that is allowed to update to the next release over WiFi.
Older ones show "bitte über USB flashen" (please flash via USB). Raise it when partitions or bootloader change;
`0.0.0` means: no restriction. Pre-release versions count as older than their release
(`0.1.0-beta.1` < `0.1.0`).

## Security

- The secrets exist only in the environment `release`. Workflows of other branches and pull requests from
  forks do not get them.
- Actions and the ESP-IDF image are pinned to checksums. To update, enter the new checksum
  (`gh api repos/<action>/commits/<tag> -q .sha`).
- Only the deploy step sees the Cloudflare token; npm runs without install scripts.
- Whoever takes over the maintainer's GitHub account can still do everything: use two-factor authentication.

## Tests

```sh
python3 -m unittest discover -s tools/release
```
