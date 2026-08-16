#!/bin/bash
# run_installation_proxy_extended.sh
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="$ROOT/logs/phase2/instproxy_extended_$STAMP"
MD="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
mkdir -p "$LOGDIR"
UDID="${1:-}"

echo "INSTPROXY_EXTENDED_START stamp=$STAMP logdir=$LOGDIR"

clang -o "$ROOT/tools/installation_proxy_extended_probe" \
  "$ROOT/tools/installation_proxy_extended_probe.c" "$MD" -framework CoreFoundation

if [ -n "$UDID" ]; then
  "$ROOT/tools/installation_proxy_extended_probe" "$UDID" \
    >"$LOGDIR/instproxy_extended.stdout.txt" 2>"$LOGDIR/instproxy_extended.stderr.txt" || true
else
  "$ROOT/tools/installation_proxy_extended_probe" \
    >"$LOGDIR/instproxy_extended.stdout.txt" 2>"$LOGDIR/instproxy_extended.stderr.txt" || true
fi

awk '
  /^QUERY_BEGIN/ { q=$2 }
  /^apps_in_pages/ { print q "\t" $2 " apps" }
  /^lookup_bundle/ { print "lookup\t" $2 }
  /^app_CFBundleIdentifier/ { print "bundle\t" $2 }
  /^app_Path/ { print "path\t" $2 }
  /^app_Container/ { print "container\t" $2 }
  /^app_ApplicationType/ { print "type\t" $2 }
  /^app_UIFileSharingEnabled/ { print "file_sharing\t" $2 }
  /^response_Error/ { print "error\t" q "\t" $2 }
' "$LOGDIR/instproxy_extended.stdout.txt" >"$LOGDIR/instproxy_summary.txt" 2>/dev/null || true

echo "INSTPROXY_EXTENDED_END"
echo "Logs: $LOGDIR"
wc -l "$LOGDIR/instproxy_extended.stdout.txt" "$LOGDIR/instproxy_summary.txt"
