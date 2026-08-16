#!/bin/bash
# run_mux_minimal_probes.sh — notification + image_mounter read-only probes
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="$ROOT/logs/phase2/mux_probes_$STAMP"
MD="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
mkdir -p "$LOGDIR"

UDID="${1:-}"

build() {
  local src="$1" bin="$2"
  clang -o "$bin" "$src" "$MD" -framework CoreFoundation
}

build "$ROOT/tools/notification_observe_probe.c" "$ROOT/tools/notification_observe_probe"
build "$ROOT/tools/image_mounter_query_probe.c" "$ROOT/tools/image_mounter_query_probe"

echo "MUX_PROBES_START stamp=$STAMP logdir=$LOGDIR"

if [ -n "$UDID" ]; then
  "$ROOT/tools/notification_observe_probe" "$UDID" \
    >"$LOGDIR/notification_observe.stdout.txt" 2>"$LOGDIR/notification_observe.stderr.txt" || true
  "$ROOT/tools/image_mounter_query_probe" "$UDID" \
    >"$LOGDIR/image_mounter_query.stdout.txt" 2>"$LOGDIR/image_mounter_query.stderr.txt" || true
else
  "$ROOT/tools/notification_observe_probe" \
    >"$LOGDIR/notification_observe.stdout.txt" 2>"$LOGDIR/notification_observe.stderr.txt" || true
  "$ROOT/tools/image_mounter_query_probe" \
    >"$LOGDIR/image_mounter_query.stdout.txt" 2>"$LOGDIR/image_mounter_query.stderr.txt" || true
fi

echo "MUX_PROBES_END"
echo "Logs: $LOGDIR"
ls -la "$LOGDIR"
