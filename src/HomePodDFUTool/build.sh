#!/bin/bash
# Build HomePod DFU Tool.app → Desktop
set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
SRC="$ROOT/Sources"
OUT_APP="${1:-$HOME/Desktop/HomePod DFU Tool.app}"
BUILD_DIR="$ROOT/.build"
mkdir -p "$BUILD_DIR"

export DEVELOPER_DIR="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"
if [[ -d "$DEVELOPER_DIR" ]]; then
  SDK="$(xcrun --sdk macosx --show-sdk-path)"
else
  unset DEVELOPER_DIR
  SDK="$(xcrun --show-sdk-path)"
fi
TARGET="arm64-apple-macosx14.0"

echo "SDK=$SDK"
echo "Compiling…"

# shellcheck disable=SC2046
xcrun swiftc -parse-as-library \
  -target "$TARGET" \
  -sdk "$SDK" \
  -O \
  -framework SwiftUI \
  -framework AppKit \
  -framework Foundation \
  $(ls "$SRC"/*.swift | sort) \
  -o "$BUILD_DIR/HomePod DFU Tool"

echo "Assembling app bundle → $OUT_APP"
rm -rf "$OUT_APP"
mkdir -p "$OUT_APP/Contents/MacOS" "$OUT_APP/Contents/Resources"
cp "$BUILD_DIR/HomePod DFU Tool" "$OUT_APP/Contents/MacOS/HomePod DFU Tool"
cp "$ROOT/Resources/Info.plist" "$OUT_APP/Contents/Info.plist"
chmod +x "$OUT_APP/Contents/MacOS/HomePod DFU Tool"

# Ad-hoc sign for local launch (Gatekeeper may still warn)
codesign --force --deep --sign - "$OUT_APP" 2>/dev/null || true

echo "OK: $OUT_APP"
file "$OUT_APP/Contents/MacOS/HomePod DFU Tool"
