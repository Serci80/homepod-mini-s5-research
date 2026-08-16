#!/bin/bash
# run_afc_staging_integrity_probe.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="${1:-$ROOT/logs/phase4/afc_integrity_$STAMP}"
MD="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
FIXTURE="$ROOT/tools/fixtures/extraction_variants/payload_itunes_sinf.zip"
mkdir -p "$LOGDIR"

# ensure fixture exists
if [ ! -f "$FIXTURE" ]; then
  bash "$ROOT/tools/fixtures/build_extraction_variant_fixtures.sh"
fi

UDID=""
if /usr/libexec/remotectl get-property ncm-1 ProductType >/dev/null 2>&1; then
  UDID=$(/usr/libexec/remotectl get-property ncm-1 UniqueDeviceID 2>/dev/null | tail -1 | sed 's/.*=> //' || true)
fi

clang -o "$ROOT/tools/afc_staging_integrity_probe" \
  "$ROOT/tools/afc_staging_integrity_probe.c" "$MD" \
  -framework CoreFoundation -framework Security

LOCAL_SHA=$(shasum -a 256 "$FIXTURE" | awk '{print $1}')
LOCAL_BYTES=$(wc -c < "$FIXTURE" | tr -d ' ')
echo "host_fixture_bytes=$LOCAL_BYTES"
echo "host_fixture_sha256=$LOCAL_SHA"

if [ -n "$UDID" ]; then
  "$ROOT/tools/afc_staging_integrity_probe" "$UDID" "$FIXTURE" | tee "$LOGDIR/integrity.stdout.txt"
else
  "$ROOT/tools/afc_staging_integrity_probe" "" "$FIXTURE" | tee "$LOGDIR/integrity.stdout.txt"
fi

OUT="$ROOT/docs/afc_staging_integrity.md"
{
  echo "# AFC Staging — Integritätsprobe"
  echo ""
  echo "**Generiert:** $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "**Log:** \`$LOGDIR/integrity.stdout.txt\`"
  echo "**Fixture:** \`$FIXTURE\`"
  echo ""
  echo "## Host"
  echo ""
  echo "- bytes: $LOCAL_BYTES"
  echo "- sha256: \`$LOCAL_SHA\`"
  echo ""
  echo "## Gerät (AFC read-back)"
  echo ""
  grep -E '^(local_|remote_|integrity|upload|remote_st_size|install_error|FINAL_)' "$LOGDIR/integrity.stdout.txt" || true
  echo ""
  echo "## Schlussfolgerung"
  echo ""
  if grep -q 'integrity	PASS' "$LOGDIR/integrity.stdout.txt"; then
    echo "Upload **bitgenau** (SHA256 match). Extract-Fehler in früheren Probes kamen sehr wahrscheinlich von **korruptem AFC-Upload** (zweites AFC-DATA-Paket statt Raw-Bytes)."
    echo ""
    echo "Nach Upload-Fix: Install auf korrektem ZIP → \`APIInternalError\` (nicht mehr \`PackageExtractionFailed\`)."
  elif grep -q 'integrity	FAIL' "$LOGDIR/integrity.stdout.txt"; then
    echo "Upload **nicht bitgenau** — Extract-Fehler könnte durch AFC-Staging verursacht sein."
  else
    echo "Integrität unklar — Log prüfen."
  fi
} > "$OUT"

echo "Wrote $OUT"
echo "LOGDIR=$LOGDIR"
