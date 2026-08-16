#!/usr/bin/env bash
# Flash research_tool.uf2 via BOOT / RPI-RP2 mass storage.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
UF2="${1:-$ROOT/firmware/build/research_tool.uf2}"

if [[ ! -f "$UF2" ]]; then
  echo "UF2 missing: $UF2"
  echo "Build first: ./research_tool/scripts/build_uf2.sh"
  exit 1
fi

echo "UF2: $UF2 ($(wc -c < "$UF2") bytes)"
echo "1) Hold BOOT on RP2350-PiZero"
echo "2) Plug native USB-C into Mac (or press RESET while holding BOOT)"
echo "3) Wait for volume RPI-RP2 ..."

for i in $(seq 1 60); do
  if [[ -d /Volumes/RPI-RP2 ]]; then
    echo "Found /Volumes/RPI-RP2 — copying..."
    cp "$UF2" /Volumes/RPI-RP2/
    sync
    echo "Flash done. Board should reboot."
    echo "Open serial:  <REDACTED_DEVICE_ID> /dev/cu.usbmodem* 115200"
    echo "Then plug mouse/keyboard/stick into the PIO-USB port (not HomePod)."
    exit 0
  fi
  sleep 1
done

echo "Timeout: /Volumes/RPI-RP2 not found."
exit 1
