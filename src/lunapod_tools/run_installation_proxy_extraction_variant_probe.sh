#!/bin/bash
# run_installation_proxy_extraction_variant_probe.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="${1:-$ROOT/logs/phase4/instproxy_extraction_variants_$STAMP}"
FIXTURES="$ROOT/tools/fixtures/extraction_variants"
MD="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
mkdir -p "$LOGDIR" "$FIXTURES"

bash "$ROOT/tools/fixtures/build_extraction_variant_fixtures.sh"

UDID=""
if /usr/libexec/remotectl get-property ncm-1 ProductType >/dev/null 2>&1; then
  UDID=$(/usr/libexec/remotectl get-property ncm-1 UniqueDeviceID 2>/dev/null | tail -1 | sed 's/.*=> //' || true)
fi

clang -o "$ROOT/tools/installation_proxy_extraction_variant_probe" \
  "$ROOT/tools/installation_proxy_extraction_variant_probe.c" "$MD" -framework CoreFoundation

if [ -n "$UDID" ]; then
  "$ROOT/tools/installation_proxy_extraction_variant_probe" "$UDID" "$FIXTURES" | tee "$LOGDIR/variants.stdout.txt"
else
  "$ROOT/tools/installation_proxy_extraction_variant_probe" "" "$FIXTURES" | tee "$LOGDIR/variants.stdout.txt"
fi

OUT="$ROOT/docs/installation_proxy_extraction_variants.md"
{
  echo "# installation_proxy — Extraction-Varianten (.ipa / iTunesMetadata / SINF)"
  echo ""
  echo "**Generiert:** $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "**Log:** \`$LOGDIR/variants.stdout.txt\`"
  echo ""
  echo "Kein Mach-O, keine echte Signatur — nur ZIP-Hülle + Platzhalter-Metadaten."
  echo ""
  echo "| Case | final_error | final_status | persisted |"
  echo "|------|-------------|--------------|-----------|"
} > "$OUT"

awk '
  /^INSTALL_BEGIN/ { label=$2; err=""; st=""; pers="" }
  /^final_error/ { err=$2 }
  /^final_status/ { st=$2 }
  /^browse_has_target/ { pers=$2 }
  /^INSTALL_END/ {
    if (label != "") printf "| `%s` | %s | %s | %s |\n", label, err, st, pers
    label=""
  }
' "$LOGDIR/variants.stdout.txt" >> "$OUT"

{
  echo ""
  grep -E '^(browse_before|browse_after|FINAL_)' "$LOGDIR/variants.stdout.txt" || true
} >> "$OUT"

echo "Wrote $OUT"
echo "LOGDIR=$LOGDIR"
