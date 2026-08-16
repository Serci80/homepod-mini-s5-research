#!/bin/bash
# run_installation_proxy_inspection_probe.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="${1:-$ROOT/logs/phase4/instproxy_inspection_$STAMP}"
FIXTURES="$ROOT/tools/fixtures/inspection"
MD="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
mkdir -p "$LOGDIR" "$FIXTURES"

bash "$ROOT/tools/fixtures/build_inspection_fixtures.sh"

UDID=""
if /usr/libexec/remotectl get-property ncm-1 ProductType >/dev/null 2>&1; then
  UDID=$(/usr/libexec/remotectl get-property ncm-1 UniqueDeviceID 2>/dev/null | tail -1 | sed 's/.*=> //' || true)
fi

clang -o "$ROOT/tools/installation_proxy_inspection_probe" \
  "$ROOT/tools/installation_proxy_inspection_probe.c" "$MD" -framework CoreFoundation

if [ -n "$UDID" ]; then
  "$ROOT/tools/installation_proxy_inspection_probe" "$UDID" "$FIXTURES" | tee "$LOGDIR/inspection.stdout.txt"
else
  "$ROOT/tools/installation_proxy_inspection_probe" "" "$FIXTURES" | tee "$LOGDIR/inspection.stdout.txt"
fi

OUT="$ROOT/docs/installation_proxy_inspection_probe.md"
{
  echo "# installation_proxy — Inspection-Probe (Payload/*.app, kein Mach-O)"
  echo ""
  echo "**Generiert:** $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "**Log:** \`$LOGDIR/inspection.stdout.txt\`"
  echo ""
  echo "Fixtures: entpackbare ZIPs mit \`Payload/com.luna.probe.inspection.app/\`, ohne Binärdatei, ohne Signatur."
  echo ""
  echo "| Case | final_error | final_status | persisted | status_chain | error_description (Auszug) |"
  echo "|------|-------------|--------------|-----------|--------------|---------------------------|"
} > "$OUT"

awk '
  /^INSTALL_BEGIN/ { label=$2; err=""; st=""; pers=""; statuses=""; edesc="" }
  /^response_Status/ { statuses=statuses (statuses?",":"") $2 }
  /^final_error/ { err=$2 }
  /^final_status/ { st=$2 }
  /^final_error_description/ {
    edesc=$2
    for (i=3;i<=NF;i++) edesc=edesc " " $i
    if (length(edesc)>80) edesc=substr(edesc,1,77) "..."
  }
  /^browse_has_target/ { pers=$2 }
  /^INSTALL_END/ {
    if (label != "") printf "| `%s` | %s | %s | %s | %s | %s |\n", label, err, st, pers, statuses, edesc
    label=""
  }
' "$LOGDIR/inspection.stdout.txt" >> "$OUT"

{
  echo ""
  echo "## Interpretation (Phase 3, ErrorDescription)"
  echo ""
  echo "Top-Level-\`Error\` ist auf audioOS meist \`APIInternalError\`. Details in \`ErrorDescription\` (IXErrorDomain)."
  echo "Explizit sichtbar: \`MissingBundleExecutable\`. \`MissingBundleIdentifier\` → IX Code 13 in ErrorDescription."
  echo "Vollständige Kette: \`docs/installation_proxy_validation_chain.md\`"
  echo ""
  echo "**Keine persistente Installation** (\`browse_has_target=no\`)."
  echo ""
  grep -E '^(browse_before|browse_after|FINAL_)' "$LOGDIR/inspection.stdout.txt" || true
} >> "$OUT"

echo "Wrote $OUT"
echo "LOGDIR=$LOGDIR"
