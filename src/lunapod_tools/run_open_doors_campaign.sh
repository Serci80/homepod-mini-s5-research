#!/bin/bash
# run_open_doors_campaign.sh — Phase 4: alle vier offenen Türen (read-only).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
SCENARIO="${1:-baseline}"
LOGDIR="${2:-$ROOT/logs/phase4/open_doors_${SCENARIO}_$STAMP}"
MD="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
CATALOG="$ROOT/tools/notification_catalog.txt"

mkdir -p "$LOGDIR"/{lockdown,image_mounter,installation_proxy,notification}

UDID=""
if /usr/libexec/remotectl get-property ncm-1 ProductType >/dev/null 2>&1; then
  UDID=$(/usr/libexec/remotectl get-property ncm-1 UniqueDeviceID 2>/dev/null | tail -1 | sed 's/.*=> //' || true)
fi
UDID_ARGS=()
[ -n "$UDID" ] && UDID_ARGS=("$UDID")

echo "OPEN_DOORS_START scenario=$SCENARIO logdir=$LOGDIR udid=${UDID:-auto}"
export LUNAPOD_ROOT="$ROOT"

# Door 1 — Lockdown domain sweep
echo "=== Door 1: Lockdown ==="
"$ROOT/tools/run_lockdown_domain_sweep.sh" "$SCENARIO" "$LOGDIR/lockdown" 2>&1 | tee "$LOGDIR/lockdown/run.log"

# Door 2 — mobile_image_mounter queries
echo "=== Door 2: mobile_image_mounter ==="
clang -o "$ROOT/tools/image_mounter_query_probe" \
  "$ROOT/tools/image_mounter_query_probe.c" "$MD" -framework CoreFoundation
if [ ${#UDID_ARGS[@]} -gt 0 ]; then
  "$ROOT/tools/image_mounter_query_probe" "${UDID_ARGS[@]}" \
    >"$LOGDIR/image_mounter/sweep.stdout.txt" 2>"$LOGDIR/image_mounter/sweep.stderr.txt" || true
else
  "$ROOT/tools/image_mounter_query_probe" \
    >"$LOGDIR/image_mounter/sweep.stdout.txt" 2>"$LOGDIR/image_mounter/sweep.stderr.txt" || true
fi

# Door 3 — installation_proxy exhaustive
echo "=== Door 3: installation_proxy ==="
clang -o "$ROOT/tools/installation_proxy_exhaustive_probe" \
  "$ROOT/tools/installation_proxy_exhaustive_probe.c" "$MD" -framework CoreFoundation
if [ ${#UDID_ARGS[@]} -gt 0 ]; then
  "$ROOT/tools/installation_proxy_exhaustive_probe" "${UDID_ARGS[@]}" \
    >"$LOGDIR/installation_proxy/exhaustive.stdout.txt" 2>"$LOGDIR/installation_proxy/exhaustive.stderr.txt" || true
else
  "$ROOT/tools/installation_proxy_exhaustive_probe" \
    >"$LOGDIR/installation_proxy/exhaustive.stdout.txt" 2>"$LOGDIR/installation_proxy/exhaustive.stderr.txt" || true
fi

# Door 4 — notification_proxy (scenario from catalog)
echo "=== Door 4: notification_proxy ==="
clang -o "$ROOT/tools/notification_multi_observe" \
  "$ROOT/tools/notification_multi_observe.c" "$MD" -framework CoreFoundation
NOTIF_ARGS=()
[ -n "$UDID" ] && NOTIF_ARGS+=("$UDID")
NOTIF_ARGS+=("$SCENARIO" "" "$CATALOG")
"$ROOT/tools/notification_multi_observe" "${NOTIF_ARGS[@]}" \
  >"$LOGDIR/notification/${SCENARIO}.stdout.txt" 2>"$LOGDIR/notification/${SCENARIO}.stderr.txt" || true

# Generate API docs from logs
echo "=== Generate docs ==="
"$ROOT/tools/generate_open_doors_api_docs.sh" "$LOGDIR" "$SCENARIO"

echo "OPEN_DOORS_END logdir=$LOGDIR"
echo "Docs: $ROOT/docs/mobile_image_mounter_api_map.md"
echo "      $ROOT/docs/installation_proxy_api_map.md"
echo "      $ROOT/docs/notification_event_map.md"
echo "      $ROOT/docs/lockdown_domain_map.md"
