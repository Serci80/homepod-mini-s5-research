#!/bin/bash
# run_notification_scenario.sh — ein Notification-Szenario mit Timestamps + Summary.
# Usage: run_notification_scenario.sh <scenario> [udid]
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SCENARIO="${1:?usage: run_notification_scenario.sh <scenario> [udid]}"
UDID="${2:-}"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="$ROOT/logs/phase4/notification_${SCENARIO}_$STAMP"
MD="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
CATALOG="$ROOT/tools/notification_catalog.txt"

mkdir -p "$LOGDIR"
export LUNAPOD_ROOT="$ROOT"

echo "NOTIFICATION_SCENARIO_START scenario=$SCENARIO logdir=$LOGDIR"
echo "Hinweis: Während des Laufs die Aktion aus notification_catalog.txt ausführen."

clang -o "$ROOT/tools/notification_multi_observe" \
  "$ROOT/tools/notification_multi_observe.c" "$MD" -framework CoreFoundation

ARGS=()
[ -n "$UDID" ] && ARGS+=("$UDID")
ARGS+=("$SCENARIO" "" "$CATALOG")

"$ROOT/tools/notification_multi_observe" "${ARGS[@]}" \
  | tee "$LOGDIR/${SCENARIO}.stdout.txt"

"$ROOT/tools/generate_notification_scenario_doc.sh" "$LOGDIR" "$SCENARIO"

echo "NOTIFICATION_SCENARIO_END logdir=$LOGDIR"
