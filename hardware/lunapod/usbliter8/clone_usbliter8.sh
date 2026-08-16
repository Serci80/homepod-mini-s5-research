#!/bin/sh
# Clone usbliter8 next to LunaPod_Export (optional external repo).
# Does NOT flash hardware. Run from hardware/usbliter8/.
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
DEST="${ROOT}/../usbliter8"
if [ -d "$DEST/.git" ]; then
  echo "EXISTS $DEST"
  git -C "$DEST" fetch --tags 2>/dev/null || true
  git -C "$DEST" status -sb
  exit 0
fi
echo "CLONE https://github.com/prdgmshift/usbliter8.git -> $DEST"
git clone --depth 1 https://github.com/prdgmshift/usbliter8.git "$DEST"
echo "NEXT: Pico SDK 2.2.0 + ARM toolchain 15.2.Rel1"
echo "BUILD: cd $DEST && cmake -S . -B build -DPICO_BOARD=waveshare_rp2350_usb_a -DPICO_SDK_PATH=\$PICO_SDK_PATH -DPICO_TOOLCHAIN_PATH=\$PICO_TOOLCHAIN_PATH && cmake --build build"
echo "FLASH: picotool load build/usbliter8.elf  # or UF2 from Releases"
