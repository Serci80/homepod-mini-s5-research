#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# shellcheck disable=SC1091
source "$ROOT/env.sh"

BUILD="$ROOT/firmware/build"
# Nested FetchContent .git can block rm in some sandboxes — force-clean carefully.
if [[ -d "$BUILD" ]]; then
  chmod -R u+w "$BUILD" 2>/dev/null || true
  rm -rf "$BUILD" || {
    echo "WARN: full clean failed; rebuilding in place"
  }
fi
mkdir -p "$BUILD"
cd "$BUILD"

cmake -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DPICO_BOARD=pico2 \
  -DPICO_PLATFORM=rp2350-arm-s \
  -DPICO_TOOLCHAIN_PATH="$PICO_TOOLCHAIN_PATH" \
  -DCMAKE_C_COMPILER="$PICO_TOOLCHAIN_PATH/bin/arm-none-eabi-gcc" \
  -DCMAKE_CXX_COMPILER="$PICO_TOOLCHAIN_PATH/bin/arm-none-eabi-g++" \
  -DCMAKE_ASM_COMPILER="$PICO_TOOLCHAIN_PATH/bin/arm-none-eabi-gcc" \
  ..

ninja research_tool

echo "UF2:"
ls -la "$BUILD/research_tool.uf2"
