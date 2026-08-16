#!/usr/bin/env bash
# fetch_nand_snapshot.sh — manually capture NANDInfo snapshot via existing GetValue-only fetch.
# Usage: ./tools/fetch_nand_snapshot.sh B
#        ./tools/fetch_nand_snapshot.sh C
#
# Writes: private/nand/snapshots/NANDInfo_<LABEL>.bin
# Does NOT modify Snapshot A. No other domains/services. No device changes beyond read-only GetValue.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LABEL="${1:-}"
if [[ -z "$LABEL" ]]; then
  echo "Usage: $0 <LABEL>" >&2
  echo "Example: $0 B" >&2
  exit 2
fi
if [[ ! "$LABEL" =~ ^[A-Za-z0-9_-]+$ ]]; then
  echo "ERROR: LABEL must be alphanumeric/[_-]" >&2
  exit 2
fi

OUT_DIR="$ROOT/private/nand/snapshots"
OUT="$OUT_DIR/NANDInfo_${LABEL}.bin"
SRC_C="$ROOT/tools/lockdown_nandinfo_fetch.c"
BIN="$ROOT/tools/lockdown_nandinfo_fetch"
MD="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"

mkdir -p "$OUT_DIR"

if [[ -e "$OUT" ]]; then
  echo "ERROR: refusing to overwrite existing $OUT" >&2
  exit 3
fi
if [[ "$LABEL" == "A" ]]; then
  echo "ERROR: Snapshot A is reserved (already secured). Use B, C, …" >&2
  exit 4
fi

# Resolve UDID via RSD property only (selection), then Lockdown GetValue NANDInfo only.
UDID="$(/usr/libexec/remotectl get-property ncm-1 UniqueDeviceID 2>/dev/null | tr -d '\n' || true)"
if [[ -z "$UDID" ]]; then
  echo "ERROR: could not read ncm-1 UniqueDeviceID via remotectl" >&2
  exit 5
fi

if [[ ! -x "$BIN" ]] || [[ "$SRC_C" -nt "$BIN" ]]; then
  echo "Building $BIN …"
  clang -o "$BIN" "$SRC_C" "$MD" -framework CoreFoundation
fi

echo "Fetching NANDInfo → $OUT"
(
  cd "$ROOT"
  "$BIN" "$UDID" "$OUT"
)

if [[ ! -f "$OUT" ]]; then
  echo "ERROR: fetch did not create $OUT" >&2
  exit 6
fi

SIZE="$(wc -c < "$OUT" | tr -d ' ')"
SHA="$(shasum -a 256 "$OUT" | awk '{print $1}')"
echo "OK label=$LABEL size=$SIZE sha256=$SHA path=$OUT"
echo "Compare example:"
echo "  /usr/bin/python3 tools/compare_nandinfo.py \\"
echo "    private/nand/snapshots/NANDInfo_A.bin \\"
echo "    private/nand/snapshots/NANDInfo_${LABEL}.bin"
