#!/bin/bash
# run_lockdown_domain_sweep.sh — Phase 4 Track 1 orchestration (read-only).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
SCENARIO="${1:-baseline}"
LOGDIR="${2:-$ROOT/logs/phase4/lockdown_domain_sweep_$STAMP}"
MD_BIN="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
BIN="$ROOT/tools/lockdown_domain_sweep"
DOMAINS="$ROOT/tools/lockdown_domain_candidates.txt"

mkdir -p "$LOGDIR/json" "$LOGDIR/plist"

echo "BUILD lockdown_domain_sweep"
clang -o "$BIN" "$ROOT/tools/lockdown_domain_sweep.c" "$MD_BIN" -framework CoreFoundation

UDID=""
if /usr/libexec/remotectl get-property ncm-1 ProductType >/dev/null 2>&1; then
  UDID=$(/usr/libexec/remotectl get-property ncm-1 UniqueDeviceID 2>/dev/null | tail -1 | sed 's/.*=> //' || true)
fi

UDID_ARGS=()
[ -n "$UDID" ] && UDID_ARGS=(--udid "$UDID")

echo "LOGDIR=$LOGDIR"
echo "SCENARIO=$SCENARIO"
echo "UDID=${UDID:-auto}"

for PASS in 1 2; do
  OUT="$LOGDIR/sweep_${SCENARIO}_pass${PASS}.stdout.txt"
  "$BIN" --outdir "$LOGDIR" --run-id "${SCENARIO}_pass${PASS}" --pass "$PASS" \
    --domains "$DOMAINS" "${UDID_ARGS[@]}" | tee "$OUT"
done

echo "CONVERT plist -> json"
for plist in "$LOGDIR"/plist/*/*.plist; do
  [ -f "$plist" ] || continue
  rel="${plist#$LOGDIR/plist/}"
  json="$LOGDIR/json/${rel%.plist}.json"
  mkdir -p "$(dirname "$json")"
  plutil -convert json -o "$json" "$plist" 2>/dev/null || cp "$plist" "$json.failed"
done

echo "GENERATE docs"
"$ROOT/tools/generate_lockdown_domain_docs.sh" "$LOGDIR" "$SCENARIO"

echo "DONE Track1 sweep: $LOGDIR"
