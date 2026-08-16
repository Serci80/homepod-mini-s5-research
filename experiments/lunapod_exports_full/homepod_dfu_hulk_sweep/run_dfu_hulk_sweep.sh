#!/bin/bash
# run_dfu_hulk_sweep.sh — sequenced Recovery/DFU entry attempts with USB watcher.
# No Restore click, no firmware, no RP2350, no EnterRecovery API.
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="$ROOT/logs/dfu_hulk_sweep/$STAMP"
EXPORTDIR="$ROOT/exports/homepod_dfu_hulk_sweep"
WATCH="$ROOT/tools/watch_homepod_usb_mode.sh"
mkdir -p "$LOGDIR" "$EXPORTDIR"
exec > >(tee "$LOGDIR/sweep.stdout.txt") 2>&1

baseline_pid="0x12b0"
new_state=0

run_watch() {
  local tid="$1" dur="${2:-30}"
  local log="$LOGDIR/${tid}.watch.txt"
  bash "$WATCH" "$dur" "$log"
  local pid ncm
  local line
  line=$(grep -E '^(STATE|CHANGE)' "$log" | tail -1)
  pid=$(echo "$line" | sed -n 's/.*pid=\(0x[0-9a-fA-F]*\).*/\1/p')
  ncm=$(echo "$line" | sed -n 's/.* ncm=\([^ ]*\).*/\1/p')
  echo "RESULT tid=$tid final_pid=${pid:-na} ncm=${ncm:-na} changes=$(grep -c '^CHANGE' "$log" || true)"
  if [ -n "${pid:-}" ] && [ "$pid" != "$baseline_pid" ] && [ "$pid" != "na" ]; then
    echo "ALERT_NEW_PID tid=$tid pid=$pid"
    new_state=1
    bash "$WATCH" 60 "$LOGDIR/${tid}_extended.watch.txt"
    return 1
  fi
  return 0
}

run_test() {
  local tid="$1" title="$2" manual="$3"
  echo ""
  echo "======== TEST $tid: $title ========"
  echo "MANUAL=$manual"
  echo "TIME $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  if [ "$manual" != "none" ]; then
    echo "OPERATOR_ACTION: $manual"
    if [ "${AUTOMATED:-0}" = "1" ]; then
      echo "AUTOMATED=1: skipping operator window (no physical action by agent)"
    else
      echo "WAIT 30s for operator (perform action in first 15s if applicable)"
      sleep 15
    fi
  fi
  run_watch "$tid" 30 || return 1
  return 0
}

echo "SWEEP_START stamp=$STAMP"
echo "BASELINE_PID=$baseline_pid"

# T00 baseline
run_test "T00" "Baseline Normal USB (no action)" "none" || exit 0

# Category A — restart/reset power paths (Apple Support)
run_test "T-A1" "Apple 108389 power cycle: unplug power 10s, replug" \
  "Unplug HomePod mini power (wall/USB-C) 10 seconds, replug; do NOT touch Restore in Finder" || exit 0

run_test "T-A2" "Apple 101607 white-flash fix: unplug 15s, replug" \
  "Unplug power 15 seconds, replug" || exit 0

run_test "T-A3" "USB-C data disconnect 10s reconnect (Mac side)" \
  "Disconnect USB-C from Mac 10 seconds, reconnect to same Mac port" || exit 0

# Category B — Restore/Finder detection (no Restore click)
run_test "T-B1" "Restore path observe: USB-C to Mac, wait (no Restore click)" \
  "Ensure USB-C connected to Mac only; orange LED if present; do NOT click Restore" || exit 0

run_test "T-B2" "USB-C connect after boot: power on then plug USB-C within 5s" \
  "Power-cycle device, when white spin starts plug USB-C to Mac within 5s" || exit 0

# Category C — documented touch reset (Apple 108389)
run_test "T-C1" "Manual factory reset touch sequence" \
  "Unplug 10s; replug; wait 10s; touch-hold top until red; hold through 3 beeps" || exit 0

run_test "T-C2" "Touch-hold only (device already powered)" \
  "Touch and hold top until red spinning light; through 3 beeps if announced" || exit 0

# Category D — USB timing + touch
run_test "T-D1" "USB-C attach while holding touch surface" \
  "Hold finger on top; connect USB-C to Mac; keep hold 15s" || exit 0

run_test "T-D2" "USB-C detach during red reset spinner" \
  "Start manual reset until red spinner; disconnect USB-C mid-sequence; wait 10s; reconnect" || exit 0

# Category E — Recovery vs DFU observation (no iPhone DFU combos)
run_test "T-E1" "Post-reset USB observe (after T-C1 if performed)" \
  "none" || exit 0

echo ""
echo "SWEEP_END new_pid_detected=$new_state"
echo "LOGDIR=$LOGDIR"

# Redact logs for export
REDACT="$EXPORTDIR/live_usb_states_redacted.txt"
: >"$REDACT"
for f in "$LOGDIR"/*.watch.txt; do
  [ -f "$f" ] || continue
  echo "# $(basename "$f")" >>"$REDACT"
  sed -E 's/ECID:[0-9A-Fa-f]+/ECID:[REDACTED]/g;s/[0-9A-Fa-f]{16}/[REDACTED]/g' "$f" >>"$REDACT"
  echo "" >>"$REDACT"
done
cp "$LOGDIR/sweep.stdout.txt" "$EXPORTDIR/sweep_chronology_redacted.txt"
sed -i '' -E 's/ECID:[0-9A-Fa-f]+/ECID:[REDACTED]/g' "$EXPORTDIR/sweep_chronology_redacted.txt" 2>/dev/null || \
  sed -E 's/ECID:[0-9A-Fa-f]+/ECID:[REDACTED]/g' "$EXPORTDIR/sweep_chronology_redacted.txt" -i

exit 0
