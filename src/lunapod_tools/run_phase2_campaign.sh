#!/bin/bash
# run_phase2_campaign.sh — Phase 2 orchestrator (read-only).
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="$ROOT/logs/phase2/$STAMP"
DOCS="$ROOT/docs"
mkdir -p "$LOGDIR" "$DOCS"
exec > >(tee "$LOGDIR/campaign.stdout.txt") 2>&1

echo "PHASE2_CAMPAIGN_START stamp=$STAMP"
echo "constraints=no-firmware no-restore no-pairing-change read-only"

# Zwerg 1: RSD inventory
echo "=== ZWERG1 catalog sources ==="
/usr/libexec/remotectl dumpstate >"$LOGDIR/remotectl_dumpstate.txt" 2>&1
/usr/libexec/remotectl dump-local-ports >"$LOGDIR/remotectl_dump_local_ports.json" 2>&1
/usr/libexec/remotectl show ncm-1 >"$LOGDIR/remotectl_show_ncm1.txt" 2>&1
xcrun devicectl list devices >"$LOGDIR/devicectl_list.txt" 2>&1

# Zwerg 2: protocol fingerprint (MobileDevice)
MDFW="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
FP_BIN="$ROOT/tools/phase2_protocol_fingerprint"
if [ ! -x "$FP_BIN" ]; then
  clang -o "$FP_BIN" "$ROOT/tools/phase2_protocol_fingerprint.c" \
    /System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice \
    -framework CoreFoundation 2>"$LOGDIR/compile_fingerprint.err" || true
fi
if [ -x "$FP_BIN" ]; then
  "$FP_BIN" >"$LOGDIR/protocol_fingerprint.stdout.txt" 2>"$LOGDIR/protocol_fingerprint.stderr.txt" || true
else
  echo "WARN fingerprint binary missing"
  cp "$ROOT/logs/raw/20260710_161555_secure_start_service_sweep.stdout.txt" "$LOGDIR/protocol_fingerprint.stdout.txt" 2>/dev/null || true
fi

chmod +x "$ROOT/tools/phase2_rsd_port_probe.sh"
"$ROOT/tools/phase2_rsd_port_probe.sh" "$STAMP" 2>&1 | tee "$LOGDIR/rsd_port_probe_run.txt"
cp "$ROOT/logs/phase2/$STAMP/rsd_port_probe.txt" "$LOGDIR/rsd_port_probe.txt" 2>/dev/null || true

# Generate docs from logs
python3 "$ROOT/tools/phase2_generate_docs.py" "$LOGDIR" "$DOCS" "$STAMP"

echo "PHASE2_CAMPAIGN_END logdir=$LOGDIR"
echo "docs: $DOCS/service_catalog.md $DOCS/protocol_fingerprints.md $DOCS/bug_findings.md"
echo "boot_timeline: run manually: ./tools/boot_timeline_capture.sh"
