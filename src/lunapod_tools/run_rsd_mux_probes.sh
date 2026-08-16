#!/bin/bash
# run_rsd_mux_probes.sh — RSD remotectl probe + installation_proxy Browse (read-only)
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="$ROOT/logs/phase2/rsd_mux_probes_$STAMP"
MD="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
mkdir -p "$LOGDIR"
UDID="${1:-}"

echo "RSD_MUX_PROBES_START stamp=$STAMP logdir=$LOGDIR"

chmod +x "$ROOT/tools/rsd_service_probe.sh"
"$ROOT/tools/rsd_service_probe.sh" "$LOGDIR"

clang -o "$ROOT/tools/installation_proxy_browse_probe" \
  "$ROOT/tools/installation_proxy_browse_probe.c" "$MD" -framework CoreFoundation

if [ -n "$UDID" ]; then
  "$ROOT/tools/installation_proxy_browse_probe" "$UDID" \
    >"$LOGDIR/installation_proxy_browse.stdout.txt" 2>"$LOGDIR/installation_proxy_browse.stderr.txt" || true
else
  "$ROOT/tools/installation_proxy_browse_probe" \
    >"$LOGDIR/installation_proxy_browse.stdout.txt" 2>"$LOGDIR/installation_proxy_browse.stderr.txt" || true
fi

# Quick summary
awk '
  /^SERVICE_BEGIN/ { svc=$2; hb=0; nc=0 }
  /^heartbeat_exit/ && $2==0 { hb=1 }
  /^netcat_exit/ && $2==0 { nc=1 }
  /^SERVICE_END/ {
    if (hb) print "RSD_HEARTBEAT_OK\t" svc "\tnetcat=" nc
    else print "RSD_FAIL\t" svc
  }
  /^TCP_BEGIN/ { ts=$2; tcp_ok=0 }
  /^tcp_connect/ && $2=="ok" { tcp_ok=1 }
  /^TCP_END/ { print "TCP\t" ts "\t" (tcp_ok ? "ok" : "fail") }
' "$LOGDIR/rsd_service_probe.stdout.txt" >"$LOGDIR/summary.txt" 2>/dev/null || true

grep -E '^(browse_total_apps|response_Status|response_Error|send_rc|AMDeviceSecureStart)' \
  "$LOGDIR/installation_proxy_browse.stdout.txt" >"$LOGDIR/installation_proxy_summary.txt" 2>/dev/null || true

echo "RSD_MUX_PROBES_END"
echo "Logs: $LOGDIR"
ls -la "$LOGDIR"
