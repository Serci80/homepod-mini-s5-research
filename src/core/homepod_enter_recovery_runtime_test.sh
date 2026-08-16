#!/usr/bin/env bash
# homepod_enter_recovery_runtime_test.sh
#
# Phase 1 (default): Trace + Lockdown-Preflight, Health-Check, RECOVERY-BEFEHL BEREIT
# Phase 2 (--send-enter-recovery): genau ein AMDeviceEnterRecovery, danach nur beobachten
# Phase 2 auf laufendem Trace (--send-only OUTDIR): kein neuer Trace
#
# Usage:
#   ./scripts/homepod_enter_recovery_runtime_test.sh [UDID]
#   ./scripts/homepod_enter_recovery_runtime_test.sh --send-enter-recovery [UDID]
#   ./scripts/homepod_enter_recovery_runtime_test.sh --send-only exports/enter_recovery_runtime_YYYYMMDD_HHMMSS [UDID]
#
set -uo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SEND=0
SEND_ONLY=0
CONTINUE_DIR=""
UDID=""

for arg in "$@"; do
  case "$arg" in
    --send-enter-recovery) SEND=1 ;;
    --send-only)
      SEND=1
      SEND_ONLY=1
      ;;
    --help|-h)
      echo "Usage: $0 [--send-enter-recovery|--send-only OUTDIR] [UDID]"
      exit 0
      ;;
    *)
      if [ "$SEND_ONLY" -eq 1 ] && [ -z "$CONTINUE_DIR" ] && [ -d "$arg" ]; then
        CONTINUE_DIR="$arg"
      elif [ -z "$UDID" ]; then
        UDID="$arg"
      fi
      ;;
  esac
done

TIMESTAMP="$(date -u +%Y%m%d_%H%M%S)"
if [ -n "$CONTINUE_DIR" ]; then
  OUTDIR="$(cd "$CONTINUE_DIR" && pwd)"
else
  OUTDIR="$ROOT/exports/enter_recovery_runtime_${TIMESTAMP}"
  mkdir -p "$OUTDIR/internal"
fi
BIN="$ROOT/tools/enter_recovery_once"
MD_BIN="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
TRACE_DEVICE="${TRACE_DEVICE:-HomePod}"
OBSERVE_SEC="${OBSERVE_SEC:-120}"

log() { printf '[%s] %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$*" | tee -a "$OUTDIR/orchestrator.log"; }

build_probe() {
  log "Baue enter_recovery_once…"
  clang -o "$BIN" "$ROOT/tools/enter_recovery_once.c" "$MD_BIN" -framework CoreFoundation
}

start_trace() {
  log "Starte Recovery-Trace (Hintergrund)…"
  TRACE_OUT="$OUTDIR/recovery_trace"
  mkdir -p "$TRACE_OUT"
  # Trace in Unterordner; STOP dort
  (
    export HEALTH_WAIT_SEC=20
    OUTDIR_OVERRIDE="$TRACE_OUT"
    # homepod_recovery_trace.sh erzeugt eigenen Timestamp — wir symlinken danach
    "$ROOT/scripts/homepod_recovery_trace.sh" "$TRACE_DEVICE"
  ) >"$OUTDIR/trace_stdout.log" 2>&1 &
  TRACE_WRAPPER_PID=$!
  echo "$TRACE_WRAPPER_PID" >"$OUTDIR/trace_wrapper.pid"

  # Warte auf TRACE BEREIT im Log (max 90s)
  local i trace_dir=""
  for i in $(seq 1 90); do
    if grep -q 'TRACE BEREIT' "$OUTDIR/trace_stdout.log" 2>/dev/null; then
      trace_dir="$(grep 'Recovery-Trace →' "$OUTDIR/trace_stdout.log" | tail -1 | awk '{print $NF}')"
      break
    fi
    sleep 1
  done

  if [ -z "$trace_dir" ] || [ ! -d "$trace_dir" ]; then
    log "FEHLER: Trace nicht bereit"
    tail -30 "$OUTDIR/trace_stdout.log" || true
    exit 1
  fi

  TRACE_DIR="$trace_dir"
  ln -sfn "$TRACE_DIR" "$OUTDIR/recovery_trace_active"
  log "Trace aktiv: $TRACE_DIR"
  if [ -f "$TRACE_DIR/logger_pids.txt" ]; then
    log "Logger-PIDs:"
    cat "$TRACE_DIR/logger_pids.txt" | tee -a "$OUTDIR/orchestrator.log"
  fi
  log "Health-Check: TRACE BEREIT bestätigt"
}

run_preflight() {
  log "Phase 1: Lockdown-Preflight (read-only)…"
  local args=(preflight)
  [ -n "$UDID" ] && args+=("$UDID")
  "$BIN" "${args[@]}" | tee "$OUTDIR/phase1_preflight.txt"
}

run_send_once() {
  log "Phase 2: Sende genau ein AMDeviceEnterRecovery…"
  local args=(send-once)
  [ -n "$UDID" ] && args+=("$UDID")
  "$BIN" "${args[@]}" | tee "$OUTDIR/phase2_enter_recovery.txt"
  local rc=${PIPESTATUS[0]}
  log "EnterRecovery abgeschlossen rc=$rc"
  log "Beobachte ${OBSERVE_SEC}s — keine weiteren Befehle…"
  sleep "$OBSERVE_SEC"
  echo "$rc" >"$OUTDIR/phase2_exit_code.txt"
}

write_status() {
  local phase="$1"
  cat >"$OUTDIR/status.md" <<EOF
# EnterRecovery Runtime Test — $phase

**Ordner:** \`$(basename "$OUTDIR")\`  
**Zeit:** $(date -u +%Y-%m-%dT%H:%M:%SZ)  
**Trace:** ${TRACE_DIR:-n/a}

## Phase 1
- Lockdown-Preflight: \`phase1_preflight.txt\`
- Trace-Log: \`trace_stdout.log\`

## Phase 2
- EnterRecovery: \`phase2_enter_recovery.txt\` (nur wenn gesendet)
- Exit code: \`phase2_exit_code.txt\`

## Beobachtung
- USB/Zeitlinie: \`recovery_trace_active/usb_timeline.txt\`
- Unified log: \`recovery_trace_active/unified_log.txt\`

EOF
}

main() {
  build_probe

  if [ "$SEND_ONLY" -eq 1 ]; then
    if [ ! -d "$OUTDIR" ]; then
      log "FEHLER: OUTDIR fehlt: $OUTDIR"
      exit 1
    fi
    if [ -L "$OUTDIR/recovery_trace_active" ]; then
      TRACE_DIR="$(readlink "$OUTDIR/recovery_trace_active")"
    fi
    if [ -z "${TRACE_DIR:-}" ] || [ ! -d "$TRACE_DIR" ]; then
      log "FEHLER: Kein aktiver Trace in $OUTDIR"
      exit 1
    fi
    log "Phase 2 (--send-only) auf bestehendem Trace: $TRACE_DIR"
    echo
    echo "════════════════════════════════════════════════════════════"
    echo " RECOVERY-BEFEHL WIRD JETZT GESENDET (Freigabe --send-only)"
    echo "════════════════════════════════════════════════════════════"
    echo
    run_send_once
    write_status "Phase 2 abgeschlossen — warte auf Entscheidung"
    log "Keine weiteren Befehle gesendet."
    echo "Trace stoppen: touch ${TRACE_DIR}/STOP"
    return
  fi

  start_trace
  run_preflight

  echo
  echo "════════════════════════════════════════════════════════════"
  echo " RECOVERY-BEFEHL BEREIT — NOCH NICHT GESENDET"
  echo "════════════════════════════════════════════════════════════"
  echo " Ordner:    $OUTDIR"
  echo " Trace:     $TRACE_DIR"
  echo " Preflight: $OUTDIR/phase1_preflight.txt"
  echo
  echo " Phase 2 (gleicher Trace) starten mit:"
  echo "   $0 --send-only $OUTDIR ${UDID:+$UDID}"
  echo "   # oder neuer Lauf:"
  echo "   $0 --send-enter-recovery ${UDID:+$UDID}"
  echo "════════════════════════════════════════════════════════════"
  echo

  write_status "Phase 1 abgeschlossen"

  if [ "$SEND" -eq 1 ]; then
    echo
    log "Explizite Freigabe: --send-enter-recovery"
    run_send_once
    write_status "Phase 2 abgeschlossen — warte auf Entscheidung"
    log "Keine weiteren Befehle gesendet. Zustand in phase2_enter_recovery.txt und Trace."
    echo
    echo "Phase 2 abgeschlossen. Trace läuft weiter bis STOP:"
    echo "  touch ${TRACE_DIR}/STOP"
  fi
}

main
