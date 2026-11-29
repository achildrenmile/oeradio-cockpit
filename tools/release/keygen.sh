#!/bin/sh
# Creates the key that signs updates (ADR 0008). Run once, by the maintainer:
#   tools/release/keygen.sh [backup-file]
# The private key goes into the secret OTA_SIGNING_KEY of the GitHub environment "release" and,
# if given, into the backup file. The public key goes into the firmware and has to be committed.
set -eu
repo=$(cd "$(dirname "$0")/../.." && pwd)
public="$repo/firmware/components/ota/ota_pubkey.pem"
backup=${1:-}

if grep -q "BEGIN PUBLIC KEY" "$public"; then
    echo "There is a key already. Replacing it locks every device out of updates until it is" >&2
    echo "flashed over USB again. Empty $public first if that is what you want." >&2
    exit 1
fi
if [ -n "$backup" ] && [ -e "$backup" ]; then
    echo "$backup exists, not overwriting it" >&2
    exit 1
fi
gh auth status >/dev/null

umask 077
work=$(mktemp -d "${XDG_RUNTIME_DIR:-/dev/shm}/otakey.XXXXXX")
trap 'rm -f "$work/key.pem"; rmdir "$work"' EXIT
openssl ecparam -name prime256v1 -genkey -noout -out "$work/key.pem"
(cd "$repo" && gh secret set OTA_SIGNING_KEY --env release <"$work/key.pem")
if [ -n "$backup" ]; then
    cp "$work/key.pem" "$backup"
    echo "Backup: $backup (keep it offline, never commit it)"
else
    echo "No backup. If the GitHub secret is lost, devices need USB for the next update."
fi
openssl pkey -in "$work/key.pem" -pubout >"$public"
chmod 0644 "$public"
echo "Public key written to $public - commit it."
