# Phase 09 – Release, web flasher, OTA

First read `CLAUDE.md`, `docs/architecture.md` and the firmware code.

## Goal
Every OM should be able to flash the T-Deck in the browser without a toolchain. After that, the
device updates itself via OTA with signed images.

## Tasks
1. **Versioning:** SemVer, git tags `firmware-vX.Y.Z`. The version goes from `git describe` into the firmware and is shown on the splash and in the settings.
2. **Release workflow** `.github/workflows/firmware-release.yml` on tag: build, merge into a single `oeradio-cockpit-tdeck-vX.Y.Z.bin` for the first flash (`esptool.py merge_bin`) plus app image for OTA, checksums, GitHub release with changelog (from Conventional Commits).
3. **Web flasher** in `web/`: static page with ESP Web Tools, manifest per version, branded (oeradio.at colours), instructions "Trackball halten, einstecken, Flashen klicken" ("hold the trackball, plug in, click Flash") in German, link to the release notes. Deployment workflow to **Cloudflare Pages** (project name and API token as GitHub Secrets, documented in the README) for `flash.oeradio.at`.
4. **OTA:**
   - Signed app images (ESP-IDF app signature verification independent of Secure Boot, or own signature with Ed25519 over the image; choose an approach and document it as ADR `0007-ota-signing.md`). The private key exists only as a GitHub Secret, the public key is in the firmware.
   - Manifest `https://flash.oeradio.at/ota/stable.json` (version, URL, SHA-256, signature, minimum version)
   - The firmware checks at startup and every 24 h, shows "Update verfügbar" ("update available") in the status bar and installs only after confirmation (key `u`) with a progress display via `esp_https_ota`
   - **Rollback:** `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`. The new firmware marks itself valid only after Wi-Fi and MQTT have succeeded once.
5. Channels `stable` and `beta`, selectable in the settings.

## Acceptance criteria
- A test tag produces a release with both binaries, the Pages site flashes a fresh device successfully (Michael tests)
- OTA from vX to vX+1 works, a tampered image is rejected, a deliberately broken image rolls back
- ADR 0007 present
