#!/bin/bash
# run_installation_proxy_staged_probe.sh — AFC dummy staging + Install/Uninstall chain
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="${1:-$ROOT/logs/phase4/instproxy_staged_$STAMP}"
MD="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
PAYLOAD="${2:-$ROOT/tools/fixtures/luna_probe_dummy.zip}"
mkdir -p "$LOGDIR"

UDID=""
if /usr/libexec/remotectl get-property ncm-1 ProductType >/dev/null 2>&1; then
  UDID=$(/usr/libexec/remotectl get-property ncm-1 UniqueDeviceID 2>/dev/null | tail -1 | sed 's/.*=> //' || true)
fi

clang -o "$ROOT/tools/installation_proxy_staged_probe" \
  "$ROOT/tools/installation_proxy_staged_probe.c" "$MD" -framework CoreFoundation

if [ -n "$UDID" ]; then
  "$ROOT/tools/installation_proxy_staged_probe" "$UDID" "$PAYLOAD" | tee "$LOGDIR/staged_probe.stdout.txt"
else
  "$ROOT/tools/installation_proxy_staged_probe" "" "$PAYLOAD" | tee "$LOGDIR/staged_probe.stdout.txt"
fi

OUT="$ROOT/docs/installation_proxy_staged_probe.md"
{
  echo "# installation_proxy — Staged Probe (AFC + Install/Uninstall)"
  echo ""
  echo "**Generiert:** $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "**Log:** \`$LOGDIR/staged_probe.stdout.txt\`"
  echo "**Payload:** \`$PAYLOAD\` (minimales leeres ZIP, kein echtes IPA)"
  echo ""
  echo "## AFC"
  echo ""
  grep -E '^(afc_via|staged|AFC_START|afc_make_dir|afc_write|afc_open|payload_bytes)' "$LOGDIR/staged_probe.stdout.txt" || true
  echo ""
  echo "## Install / Uninstall"
  echo ""
  awk '
    /^INST_CMD_BEGIN/ { label=$2; st=""; err=""; pages="" }
    /^final_status/ { st=$2 }
    /^final_error/ { err=$2 }
    /^response_pages/ { pages=$2 }
    /^INST_CMD_END/ { printf "| `%s` | %s | %s | %s |\n", label, st, err, pages }
  ' "$LOGDIR/staged_probe.stdout.txt" | {
    echo "| Phase | final_status | final_error | pages |"
    echo "|-------|--------------|-------------|-------|"
    cat
  }
  echo ""
  echo "## Browse (dummy in inventory?)"
  echo ""
  awk '/^BROWSE_BEGIN/ { l=$2 } /^browse_has_dummy/ { printf "- `%s`: %s\n", l, $2 }' "$LOGDIR/staged_probe.stdout.txt"
  echo ""
  echo "## Interpretation"
  echo ""
  echo "- \`MissingPackagePath\` (Schema-Probe ohne Datei) = **Paketdatei am Pfad fehlt**, nicht fehlender XML-Key."
  echo "- Mit AFC-Datei in \`PublicStaging/\`: \`PackageExtractionFailed\` (leeres ZIP, kein IPA)."
  echo "- \`Uninstall\` für nicht installierte Bundle-ID: \`Complete\`, Inventar unverändert (No-Op)."
  echo ""
  echo ""
  grep '^FINAL_device_alive' "$LOGDIR/staged_probe.stdout.txt" || true
} > "$OUT"

echo "Wrote $OUT"
echo "LOGDIR=$LOGDIR"
