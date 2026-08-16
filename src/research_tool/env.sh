#!/usr/bin/env bash
# Reproducible env for Research Tool (H-BOOT-008+)
set -euo pipefail

# Resolve this script's directory (bash or zsh when sourced)
if [ -n "${BASH_SOURCE[0]:-}" ]; then
  _ENV_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
elif [ -n "${ZSH_VERSION:-}" ]; then
  _ENV_DIR="$(cd "$(dirname "${(%):-%x}")" && pwd)"
else
  _ENV_DIR="$(cd "$(dirname "$0")" && pwd)"
fi
_REPO="$(cd "$_ENV_DIR/.." && pwd)"

export PICO_SDK_PATH="${PICO_SDK_PATH:-$_REPO/vendor/pico-sdk}"
export PICO_PIO_USB_PATH="${PICO_PIO_USB_PATH:-$_REPO/vendor/Pico-PIO-USB}"

# Prefer vendored Arm GNU toolchain (has nosys.specs). Homebrew gcc often lacks newlib.
if [ -z "${PICO_TOOLCHAIN_PATH:-}" ]; then
  CAND="$_REPO/vendor/pico-toolchain/arm-gnu-toolchain-14.2.rel1-darwin-arm64-arm-none-eabi"
  if [ -x "$CAND/bin/arm-none-eabi-gcc" ]; then
    export PICO_TOOLCHAIN_PATH="$CAND"
    export PATH="$CAND/bin:$PATH"
  fi
fi

echo "PICO_SDK_PATH=$PICO_SDK_PATH"
echo "PICO_PIO_USB_PATH=$PICO_PIO_USB_PATH"
echo "PICO_TOOLCHAIN_PATH=${PICO_TOOLCHAIN_PATH:-}"
echo "arm-none-eabi-gcc=$(command -v arm-none-eabi-gcc)"
command -v cmake >/dev/null
command -v ninja >/dev/null
command -v arm-none-eabi-gcc >/dev/null
SPECS="$(arm-none-eabi-gcc -print-file-name=nosys.specs)"
echo "nosys.specs=$SPECS"
case "$SPECS" in
  *nosys.specs) ;;
  *) echo "ERROR: nosys.specs missing"; exit 1 ;;
esac
if [ "$SPECS" = "nosys.specs" ] || [ ! -f "$SPECS" ]; then
  echo "ERROR: nosys.specs not found for $(command -v arm-none-eabi-gcc)"
  exit 1
fi
test -f "$PICO_SDK_PATH/pico_sdk_init.cmake"
test -f "$PICO_PIO_USB_PATH/CMakeLists.txt"
echo "env OK"
