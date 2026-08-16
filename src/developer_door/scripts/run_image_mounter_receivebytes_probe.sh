#!/bin/bash
# run_image_mounter_receivebytes_probe.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="${1:-$ROOT/logs/phase4/mim_receivebytes_$STAMP}"
MD="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
mkdir -p "$LOGDIR"

UDID=""
if /usr/libexec/remotectl get-property ncm-1 ProductType >/dev/null 2>&1; then
  UDID=$(/usr/libexec/remotectl get-property ncm-1 UniqueDeviceID 2>/dev/null | tail -1 | sed 's/.*=> //' || true)
fi

clang -o "$ROOT/tools/image_mounter_receivebytes_probe" \
  "$ROOT/tools/image_mounter_receivebytes_probe.c" "$MD" -framework CoreFoundation

if [ -n "$UDID" ]; then
  "$ROOT/tools/image_mounter_receivebytes_probe" "$UDID" | tee "$LOGDIR/receivebytes.stdout.txt"
else
  "$ROOT/tools/image_mounter_receivebytes_probe" | tee "$LOGDIR/receivebytes.stdout.txt"
fi

OUT="$ROOT/docs/mobile_image_mounter_receivebytes_probe.md"
{
  echo "# mobile_image_mounter — ReceiveBytes Probe"
  echo ""
  echo "**Generiert:** $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "**Log:** \`$LOGDIR/receivebytes.stdout.txt\`"
  echo ""
  echo "| Case | final_status | final_error | alive |"
  echo "|------|--------------|-------------|-------|"
} > "$OUT"

awk '
  /^RB_PROBE_BEGIN/ { label=$2; st=""; err=""; alive="" }
  /^final_status/ { st=$2 }
  /^final_error/ { err=$2 }
  /^device_alive/ { alive=$2 }
  /^RB_PROBE_END/ {
    printf "| `%s` | %s | %s | %s |\n", label, st, err, alive
  }
' "$LOGDIR/receivebytes.stdout.txt" >> "$OUT"

grep '^FINAL_device_alive' "$LOGDIR/receivebytes.stdout.txt" >> "$OUT" || true
echo "Wrote $OUT"
echo "LOGDIR=$LOGDIR"
