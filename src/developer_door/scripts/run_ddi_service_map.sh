#!/bin/bash
# run_ddi_service_map.sh — DDI vs baseline service inventory (read-only)
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="$ROOT/logs/phase2/ddi_service_map_$STAMP"
MD="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
mkdir -p "$LOGDIR"

UDID="${1:-}"

echo "DDI_MAP_START stamp=$STAMP logdir=$LOGDIR"

clang -o "$ROOT/tools/ddi_service_discovery" \
  "$ROOT/tools/ddi_service_discovery.c" "$MD" -framework CoreFoundation

clang -o "$ROOT/tools/image_mounter_query_probe" \
  "$ROOT/tools/image_mounter_query_probe.c" "$MD" -framework CoreFoundation 2>/dev/null || true

/usr/libexec/remotectl dumpstate >"$LOGDIR/remotectl_dumpstate.txt" 2>&1 || true
/usr/libexec/remotectl show ncm-1 >"$LOGDIR/remotectl_show_ncm1.txt" 2>&1 || true
/usr/libexec/remotectl dump-local-ports ncm-1 >"$LOGDIR/remotectl_dump_local_ports.json" 2>&1 || true

xcrun devicectl list devices >"$LOGDIR/devicectl_list.txt" 2>&1 || true
if [ -n "$UDID" ]; then xcrun devicectl device info details --device "$UDID" >"$LOGDIR/devicectl_info_details.txt" 2>&1 || true; fi
xcrun devicectl device info ddiServices --device "${UDID}" --no-auto-mount-ddis \
  >"$LOGDIR/devicectl_ddiServices.txt" 2>&1 || true

if [ -n "$UDID" ]; then
  "$ROOT/tools/image_mounter_query_probe" "$UDID" >"$LOGDIR/image_mounter_state.txt" 2>&1 || true
  "$ROOT/tools/ddi_service_discovery" "$UDID" >"$LOGDIR/ddi_service_discovery.stdout.txt" 2>&1 || true
else
  "$ROOT/tools/image_mounter_query_probe" >"$LOGDIR/image_mounter_state.txt" 2>&1 || true
  "$ROOT/tools/ddi_service_discovery" >"$LOGDIR/ddi_service_discovery.stdout.txt" 2>&1 || true
fi

# Summarize SecureStart RC 0 services
awk '
  /^SERVICE_BEGIN/ { svc=$2 }
  /^category/ { cat=$2 }
  /^SecureStart_rc/ { rc=$2 }
  /^connect_ok/ { ok=$2 }
  /^SERVICE_END/ {
    if (rc == 0 && ok == "yes") print "REACHABLE\t" cat "\t" svc
    else if (cat == "ddi_expected") print "DDI_ABSENT\t" svc "\trc=" rc
  }
' "$LOGDIR/ddi_service_discovery.stdout.txt" >"$LOGDIR/summary_reachability.txt"

echo "DDI_MAP_END"
echo "Logs: $LOGDIR"
ls -la "$LOGDIR"
