#!/bin/bash
# run_installation_proxy_schema_probe.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="${1:-$ROOT/logs/phase4/instproxy_schema_$STAMP}"
MD="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
mkdir -p "$LOGDIR"

UDID=""
if /usr/libexec/remotectl get-property ncm-1 ProductType >/dev/null 2>&1; then
  UDID=$(/usr/libexec/remotectl get-property ncm-1 UniqueDeviceID 2>/dev/null | tail -1 | sed 's/.*=> //' || true)
fi

clang -o "$ROOT/tools/installation_proxy_schema_probe" \
  "$ROOT/tools/installation_proxy_schema_probe.c" "$MD" -framework CoreFoundation

if [ -n "$UDID" ]; then
  "$ROOT/tools/installation_proxy_schema_probe" "$UDID" | tee "$LOGDIR/schema_probe.stdout.txt"
else
  "$ROOT/tools/installation_proxy_schema_probe" | tee "$LOGDIR/schema_probe.stdout.txt"
fi

OUT="$ROOT/docs/installation_proxy_schema_probe.md"
{
  echo "# installation_proxy — Schema-Probe (korrigiertes PackagePath)"
  echo ""
  echo "**Generiert:** $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "**Log:** \`$LOGDIR/schema_probe.stdout.txt\`"
  echo ""
  echo "| Case | Command | final_status | final_error | pages | alive |"
  echo "|------|---------|--------------|-------------|-------|-------|"
} > "$OUT"

awk '
  /^SCHEMA_PROBE_BEGIN/ { label=$2; cmd=""; pp=""; err=""; st=""; pages=""; alive="" }
  /^command/ { cmd=$2 }
  /^package_path/ { pp=$2 }
  /^final_status/ { st=$2 }
  /^final_error/ { err=$2 }
  /^response_pages/ { pages=$2 }
  /^device_alive/ { alive=$2 }
  /^SCHEMA_PROBE_END/ {
    printf "| `%s` | `%s` | %s | %s | %s | %s |\n", label, cmd, st, err, pages, alive
  }
' "$LOGDIR/schema_probe.stdout.txt" >> "$OUT"

echo "Wrote $OUT"
echo "LOGDIR=$LOGDIR"
