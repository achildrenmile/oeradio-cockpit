#!/bin/sh
# Rebuilds every generated asset of the firmware from the sources. Needs Docker.
set -eu
repo=$(cd "$(dirname "$0")/.." && pwd)
docker build --quiet --tag oeradio-cockpit-assets "$repo/assets/tools" >/dev/null
docker run --rm --network none --user "$(id -u):$(id -g)" --volume "$repo:/repo" \
    oeradio-cockpit-assets python3 /repo/assets/tools/build_assets.py
