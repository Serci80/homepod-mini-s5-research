#!/bin/bash
# run_house_arrest_probes.sh — house_arrest vend + assertion_agent (read-only)
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="$ROOT/logs/phase2/house_arrest_probes_$STAMP"
MD="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
mkdir -p "$LOGDIR"
UDID="${1:-}"

echo "HOUSE_ARREST_PROBES_START stamp=$STAMP logdir=$LOGDIR"

clang -o "$ROOT/tools/house_arrest_vend_probe" \
  "$ROOT/tools/house_arrest_vend_probe.c" "$MD" -framework CoreFoundation
clang -o "$ROOT/tools/assertion_agent_probe" \
  "$ROOT/tools/assertion_agent_probe.c" "$MD" -framework CoreFoundation

if [ -n "$UDID" ]; then
  "$ROOT/tools/house_arrest_vend_probe" "$UDID" \
    >"$LOGDIR/house_arrest_vend.stdout.txt" 2>"$LOGDIR/house_arrest_vend.stderr.txt" || true
  "$ROOT/tools/assertion_agent_probe" "$UDID" \
    >"$LOGDIR/assertion_agent.stdout.txt" 2>"$LOGDIR/assertion_agent.stderr.txt" || true
else
  "$ROOT/tools/house_arrest_vend_probe" \
    >"$LOGDIR/house_arrest_vend.stdout.txt" 2>"$LOGDIR/house_arrest_vend.stderr.txt" || true
  "$ROOT/tools/assertion_agent_probe" \
    >"$LOGDIR/assertion_agent.stdout.txt" 2>"$LOGDIR/assertion_agent.stderr.txt" || true
fi

awk '
  /^VEND_BEGIN/ { cmd=$2; bid=$3; ok=0 }
  /^response_Status/ && $2=="Complete" { ok=1 }
  /^response_Error/ { err=$2 }
  /^vend_mode/ { mode=$2 }
  /^afc_dir_entries_approx/ { ents=$2 }
  /^VEND_END/ {
    if (ok) print "VEND_OK\t" cmd "\t" bid "\tmode=" mode "\tentries=" ents
    else print "VEND_FAIL\t" cmd "\t" bid "\terr=" err
  }
' "$LOGDIR/house_arrest_vend.stdout.txt" >"$LOGDIR/house_arrest_summary.txt" 2>/dev/null || true

grep -E '^(response_|send_rc|idle_recv|SecureStart)' \
  "$LOGDIR/assertion_agent.stdout.txt" >"$LOGDIR/assertion_agent_summary.txt" 2>/dev/null || true

echo "HOUSE_ARREST_PROBES_END"
echo "Logs: $LOGDIR"
ls -la "$LOGDIR"
