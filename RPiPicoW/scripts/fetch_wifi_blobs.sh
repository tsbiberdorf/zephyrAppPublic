#!/bin/sh
# Fetch Infineon CYW43439 WiFi blobs required for Pico W build.
# Run from RPiPicoW or apps-public. Uses zephyrproject at ../../zephyrproject by default.
# Usage: ./fetch_wifi_blobs.sh [zephyrproject_path]

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
RPI_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
BASE="$(cd "$RPI_DIR/../.." && pwd)"
ZEPHYR_PROJECT="${1:-$BASE/zephyrproject}"

if [ -z "$ZEPHYR_PROJECT" ] || [ ! -d "$ZEPHYR_PROJECT" ]; then
    ZEPHYR_PROJECT="${ZEPHYR_PROJECT_ROOT:-}"
fi
if [ -z "$ZEPHYR_PROJECT" ] || [ ! -d "$ZEPHYR_PROJECT" ]; then
    echo "Zephyr project root not found. Set ZEPHYR_PROJECT_ROOT or pass as first argument." >&2
    exit 1
fi

cd "$ZEPHYR_PROJECT" || exit 1
echo "Fetching Infineon blobs (CYW43439 for Pico W) from $ZEPHYR_PROJECT ..."
west blobs fetch hal_infineon
if [ $? -eq 0 ]; then
    echo "Done. You can build RPiPicoW with WiFi enabled."
fi
