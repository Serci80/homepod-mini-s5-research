#!/usr/bin/env bash
# run_controlled_after_CD.sh
# After manual snapshots C and D exist, write:
#   private/nand/analysis/B_vs_C_idle.txt
#   private/nand/analysis/C_vs_D_music.txt
#   private/nand/analysis/B_C_D_classification.txt
#
# Does not fetch. Does not modify A/B. No other Lockdown domains.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SNAP="$ROOT/private/nand/snapshots"
OUT="$ROOT/private/nand/analysis"
PY=/usr/bin/python3
CMP="$ROOT/tools/compare_nandinfo.py"

for lab in B C D; do
  f="$SNAP/NANDInfo_${lab}.bin"
  if [[ ! -f "$f" ]]; then
    echo "ERROR: missing $f — fetch manually first:" >&2
    echo "  ./tools/fetch_nand_snapshot.sh ${lab}" >&2
    exit 2
  fi
done

mkdir -p "$OUT"

echo "Writing B_vs_C_idle.txt …"
"$PY" "$CMP" \
  "$SNAP/NANDInfo_B.bin" "$SNAP/NANDInfo_C.bin" \
  --labels B C \
  --write-pair-report "$OUT/B_vs_C_idle.txt" \
  --max-changed-print 500 \
  >/dev/null

echo "Writing C_vs_D_music.txt …"
"$PY" "$CMP" \
  "$SNAP/NANDInfo_C.bin" "$SNAP/NANDInfo_D.bin" \
  --labels C D \
  --write-pair-report "$OUT/C_vs_D_music.txt" \
  --max-changed-print 500 \
  >/dev/null

echo "Writing B_C_D_classification.txt …"
"$PY" "$CMP" --classify-bcd \
  "$SNAP/NANDInfo_B.bin" \
  "$SNAP/NANDInfo_C.bin" \
  "$SNAP/NANDInfo_D.bin" \
  --classify-out "$OUT/B_C_D_classification.txt"

echo "OK"
ls -la "$OUT/B_vs_C_idle.txt" "$OUT/C_vs_D_music.txt" "$OUT/B_C_D_classification.txt"
