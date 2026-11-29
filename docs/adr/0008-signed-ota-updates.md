# 0008 – Signed updates over Wi-Fi

- **Status:** Accepted
- **Date:** 2026-11-29

## Context
After the first flash, devices should update themselves without a toolchain and without a cable. The update
source is publicly reachable, so a compromised web server or a modified image must not be able to put
foreign software on the devices. A failed update must not brick any device. The
TouchDown has 4 MB flash and no PSRAM; space and memory are tight.

## Decision
**Our own signature over the app image, ECDSA P-256 with SHA-256.**

- Per channel (`stable`, `beta`) there is a manifest at `https://flash.oeradio.at/ota/<channel>.json` with
  version, minimum version, URL, size, SHA-256 and signature per board.
- What is signed is the text `oeradio-cockpit-ota-1`, board, version, minimum version, size, SHA-256, each
  separated by a newline. This way neither board nor version can be relabelled. The URL is
  not signed; the hash secures the content.
- The device checks the signature before the download, downloads with `esp_https_ota`, compares size and hash
  of what is in flash, and only then switches over. The version in the image must match the manifest.
- Only a **newer** version is installed, and only after confirmation on the device.
- The private key is stored as the GitHub secret `OTA_SIGNING_KEY`, the public one in
  `firmware/components/ota/ota_pubkey.pem`. The release workflow only builds commits from `main` and aborts
  if the two keys do not belong together.
- **Rollback** (`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`): new firmware runs on probation until Wi-Fi
  and MQTT have been connected once. If the device restarts before that (crash, power loss), the old one
  comes back.

## Alternatives
- **Ed25519:** not included in mbedTLS 3.6; it would need an additional library in the tight flash.
  ECDSA P-256 is in the build for TLS anyway.
- **Secure Boot / ESP-IDF signature verification:** depending on the variant, burns eFuses or ties to a
  chip revision. Hobbyists should still be able to flash their device themselves.
- **HTTPS only:** protects the transport, not against a compromised web server or Cloudflare account.
- **Images as GitHub release downloads:** redirects and missing CORS headers for the web flasher.

## Consequences
- If the private key is lost, no device can be updated over Wi-Fi any more (USB required).
  Whoever has it can send software to all devices. It belongs in the secret and in an offline backup.
- Forks need their own key and their own address (`CONFIG_COCKPIT_OTA_URL`). Without a
  key the firmware builds but offers no updates.
- Devices that are already flashed need USB once so that the bootloader with rollback gets onto them.
- A version that starts but cannot establish a connection stays active until the next restart.
- On the TouchDown, MQTT pauses during check and download, because there is not reliably enough memory for two
  TLS connections.
- OTA takes about 50 KB of flash.
- Signature protection does not mean device protection: whoever holds the device can flash anything.
