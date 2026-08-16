#!/bin/bash
# run_phase3_probes.sh — notification extended + assertion extended + devicectl diagnostics
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="$ROOT/logs/phase2/phase3_$STAMP"
MD="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
UDID="${1:-}"
mkdir -p "$LOGDIR"

echo "PHASE3_START stamp=$STAMP logdir=$LOGDIR"

clang -o "$ROOT/tools/notification_observe_extended_probe" \
  "$ROOT/tools/notification_observe_extended_probe.c" "$MD" -framework CoreFoundation
clang -o "$ROOT/tools/assertion_agent_extended_probe" \
  "$ROOT/tools/assertion_agent_extended_probe.c" "$MD" -framework CoreFoundation

NOTIFY_SEC="${NOTIFY_SEC:-60}"
if [ -n "$UDID" ]; then
  "$ROOT/tools/notification_observe_extended_probe" "$UDID" "$NOTIFY_SEC" \
    >"$LOGDIR/notification_extended.stdout.txt" 2>"$LOGDIR/notification_extended.stderr.txt" || true
  "$ROOT/tools/assertion_agent_extended_probe" "$UDID" \
    >"$LOGDIR/assertion_extended.stdout.txt" 2>"$LOGDIR/assertion_extended.stderr.txt" || true
else
  "$ROOT/tools/notification_observe_extended_probe" "" "$NOTIFY_SEC" \
    >"$LOGDIR/notification_extended.stdout.txt" 2>"$LOGDIR/notification_extended.stderr.txt" || true
  "$ROOT/tools/assertion_agent_extended_probe" \
    >"$LOGDIR/assertion_extended.stdout.txt" 2>"$LOGDIR/assertion_extended.stderr.txt" || true
fi

"$ROOT/tools/run_diagnostics_path_probe.sh" 2>&1 | tee "$LOGDIR/diagnostics_path.log"
DIAG_LOG=$(ls -td "$ROOT/logs/phase2/diagnostics_path_"* 2>/dev/null | head -1)
ln -sf "$DIAG_LOG" "$ROOT/logs/phase2/diagnostics_path_latest" 2>/dev/null || true

awk '
  /^observe_send/ { print }
  /^recv_messages/ { print }
  /^event_/ { print }
  /^QUERY_BEGIN/ { q=$2 }
  /^receive_socket_rc/ { print q "\trecv=" $2 }
  /^response_key/ && $2 ~ /Error|Status|Assertion/ { print q "\t" $2 }
  /^response_value/ { print q "\tvalue=" $2 }
' "$LOGDIR/notification_extended.stdout.txt" "$LOGDIR/assertion_extended.stdout.txt" \
  >"$LOGDIR/phase3_summary.txt" 2>/dev/null || true

echo "PHASE3_END"
echo "Logs: $LOGDIR"
wc -l "$LOGDIR"/*.stdout.txt "$LOGDIR/phase3_summary.txt" 2>/dev/null | tail -5
