#!/bin/bash
# run_incoming_payload_probe.sh — safe incoming-data capability matrix.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="${1:-$ROOT/logs/phase4/incoming_payload_$STAMP}"
MD="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
mkdir -p "$LOGDIR"

UDID=""
if /usr/libexec/remotectl get-property ncm-1 ProductType >/dev/null 2>&1; then
  UDID=$(/usr/libexec/remotectl get-property ncm-1 UniqueDeviceID 2>/dev/null | tail -1 | sed 's/.*=> //' || true)
fi

echo "INCOMING_PAYLOAD_PROBE_START logdir=$LOGDIR udid=${UDID:-auto}"

clang -o "$ROOT/tools/incoming_payload_probe" \
  "$ROOT/tools/incoming_payload_probe.c" "$MD" -framework CoreFoundation

if [ -n "$UDID" ]; then
  "$ROOT/tools/incoming_payload_probe" "$UDID" | tee "$LOGDIR/probe.stdout.txt"
else
  "$ROOT/tools/incoming_payload_probe" | tee "$LOGDIR/probe.stdout.txt"
fi

"$ROOT/tools/generate_incoming_payload_matrix.sh" "$LOGDIR/probe.stdout.txt"

echo "INCOMING_PAYLOAD_PROBE_END logdir=$LOGDIR"
