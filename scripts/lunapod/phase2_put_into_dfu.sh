#!/usr/bin/env bash
# phase2_put_into_dfu.sh — Phase 2: EnterRecovery → Restorable-Match → Prompt → PutIntoDFU → 120s Beobachtung
set -uo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUTDIR="${1:-$ROOT/exports/put_into_dfu_runtime_20260711_181047}"
UDID="${2:-<REDACTED_DEVICE_ID>}"
CONFIRM_YES=0
OBSERVE_SEC="${OBSERVE_SEC:-120}"
BIN="$ROOT/tools/put_into_dfu_phase2"
MD_BIN="/Library/Apple/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
IRECOVERY="${IRECOVERY:-/opt/homebrew/bin/irecovery}"
CRASH_SRC="${HOME}/Library/Logs/DiagnosticReports"
CRASH_DST="$OUTDIR/internal/crashlogs"
DOC="$ROOT/docs/DFU_PUTINTO_RUNTIME_TEST.md"
USB_LOG="$OUTDIR/internal/usb_phase2_timeline.txt"
IREC_LOG="$OUTDIR/internal/irecovery_phase2.txt"

shift 2 2>/dev/null || true
for arg in "$@"; do
  case "$arg" in
    --confirm-yes) CONFIRM_YES=1 ;;
  esac
done

mkdir -p "$OUTDIR/internal" "$CRASH_DST"
log() { printf '[%s] %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$*" | tee -a "$OUTDIR/orchestrator.log"; }

capture_crashlogs() {
  find "$CRASH_SRC" -maxdepth 1 -type f -name '*put_into_dfu*' -mmin -10 -exec cp -a {} "$CRASH_DST/" \; 2>/dev/null || true
}

classify_pid() {
  local pid="$1"
  pid=$(echo "$pid" | tr '[:upper:]' '[:lower:]')
  case "$pid" in
    0x12b0|4784) echo "bootedos_0x12B0" ;;
    0x1281|4737) echo "recovery_0x1281" ;;
    0x1227|4647) echo "dfu_0x1227" ;;
    0x12ac|4780) echo "restoreos_0x12AC" ;;
    ""|"?"|"na") echo "no_device" ;;
    *) echo "other_${pid}" ;;
  esac
}

ioreg_apple_device_block() {
  ioreg -p IOUSB -l -w 0 2>/dev/null | awk '
    /\+-o HomePod@/ {p=1}
    /\+-o Apple Mobile Device \(Recovery Mode\)@/ {p=1}
    /\+-o Apple Mobile Device \(DFU Mode\)@/ {p=1}
    p {print}
    p && /^  [^ ]/ {exit}
  ' || true
}

detect_apple_pid() {
  ioreg_apple_device_block | awk -F'= ' '/"idProduct"/{gsub(/;/,"",$2); printf "0x%04X", $2+0; exit}'
}

usb_poll_once() {
  local tag="$1"
  local ts block vid pid prod present
  ts="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  block=$(ioreg_apple_device_block)
  if [ -n "$block" ]; then
    present=yes
    vid=$(echo "$block" | awk -F'= ' '/idVendor/{gsub(/;/,"",$2); printf "0x%04X", $2+0; exit}')
    pid=$(echo "$block" | awk -F'= ' '/"idProduct"/{gsub(/;/,"",$2); printf "0x%04X", $2+0; exit}')
    prod=$(echo "$block" | awk -F'"' '/"USB Product Name"/{print $4; exit}')
  else
    present=no; vid=na; pid=na; prod=na
  fi
  local cls; cls=$(classify_pid "${pid:-na}")
  printf '%s\tevent=%s\tpresent=%s\tvid=%s\tpid=%s\tproduct=%s\tclass=%s\n' \
    "$ts" "$tag" "$present" "${vid:-na}" "${pid:-na}" "${prod:-na}" "$cls" >>"$USB_LOG"
  echo "$ts $tag present=$present vid=${vid:-na} pid=${pid:-na} class=$cls"
}

run_irecovery_q() {
  local tag="$1"
  local ts out
  ts="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  {
    echo "=== $ts tag=$tag ==="
    if [ -x "$IRECOVERY" ]; then
      "$IRECOVERY" -q 2>&1 || true
    else
      echo "irecovery_missing"
    fi
  } >>"$IREC_LOG"
}

usb_watch_background() {
  local stop="$OUTDIR/internal/usb_watch.stop"
  rm -f "$stop"
  (
    last_pid=""
    while [ ! -f "$stop" ]; do
      block=$(ioreg_apple_device_block)
      if [ -n "$block" ]; then
        pid=$(echo "$block" | awk -F'= ' '/"idProduct"/{gsub(/;/,"",$2); printf "0x%04X", $2+0; exit}')
      else
        pid="absent"
      fi
      if [ "$pid" != "$last_pid" ]; then
        if [ "$last_pid" != "" ]; then
          usb_poll_once "CHANGE_${last_pid}_TO_${pid}"
          run_irecovery_q "after_change_${pid}"
        else
          usb_poll_once "INITIAL_${pid}"
          run_irecovery_q "initial_${pid}"
        fi
        last_pid="$pid"
      fi
      sleep 1
    done
  ) &
  echo $! >"$OUTDIR/internal/usb_watch.pid"
}

stop_usb_watch() {
  touch "$OUTDIR/internal/usb_watch.stop" 2>/dev/null || true
  if [ -f "$OUTDIR/internal/usb_watch.pid" ]; then
    kill "$(cat "$OUTDIR/internal/usb_watch.pid")" 2>/dev/null || true
  fi
}

evaluate_phase2() {
  local api_rc put_sent before_cls after_cls verdict mre
  api_rc="$(grep '^PUT_INTO_DFU_RC' "$OUTDIR/phase2_put_into_dfu.txt" 2>/dev/null | awk '{print $2}' | head -1 || echo na)"
  put_sent="$(grep '^PUT_INTO_DFU_SENT' "$OUTDIR/phase2_put_into_dfu.txt" 2>/dev/null | awk '{print $2}' || echo no)"
  mre="$(grep '^MREPutIntoDFU_DLSYM' "$OUTDIR/phase2_put_into_dfu.txt" 2>/dev/null | awk '{print $2}' || echo na)"
  before_cls="$(grep 'before_putintodfu' "$USB_LOG" 2>/dev/null | tail -1 | awk '{print $NF}' || echo na)"
  after_cls="$(tail -1 "$USB_LOG" 2>/dev/null | awk '{print $NF}' || echo na)"

  if [ "$put_sent" != "yes" ]; then
    verdict="aborted_before_putintodfu"
  elif [ "$after_cls" = "dfu_0x1227" ]; then
    verdict="dfu_0x1227_confirmed"
  elif [ "$after_cls" = "recovery_0x1281" ]; then
    verdict="recovery_0x1281_unchanged_not_dfu"
  elif [ "$after_cls" = "bootedos_0x12B0" ]; then
    verdict="bootedos_0x12B0_no_op_or_revert"
  elif [ "$after_cls" = "no_device" ]; then
    verdict="no_device_after_call"
  else
    verdict="inconclusive_${after_cls}"
  fi

  cat >"$OUTDIR/evaluation.txt" <<EOF
phase=2_complete
put_into_dfu_sent=$put_sent
put_into_dfu_rc=$api_rc
mre_dlsym=$mre
usb_class_before_putintodfu=$before_cls
usb_class_after_observe=$after_cls
verdict=$verdict
note=rc_zero_alone_is_not_dfu_proof
EOF
}

log "Phase 2 start — OUTDIR=$OUTDIR UDID=$UDID"
START_TS="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
: >"$USB_LOG"
: >"$IREC_LOG"

clang -o "$BIN" "$ROOT/tools/put_into_dfu_phase2.c" "$MD_BIN" -framework CoreFoundation -ldl \
  || { log "Build fehlgeschlagen"; exit 2; }
log "Build OK"

usb_poll_once "phase2_start"
run_irecovery_q "phase2_start"
usb_watch_background

set +e
ARGS=(run "$UDID")
CURRENT_PID=$(detect_apple_pid)
if [ "$CURRENT_PID" = "0x1281" ]; then
  log "Gerät bereits in Recovery (0x1281) — EnterRecovery wird übersprungen"
  ARGS+=(--already-in-recovery)
fi
[ "$CONFIRM_YES" -eq 1 ] && ARGS+=(--confirm-yes)
"$BIN" "${ARGS[@]}" 2>&1 | tee "$OUTDIR/phase2_put_into_dfu.txt"
RC=${PIPESTATUS[0]}
set -e
echo "$RC" >"$OUTDIR/phase2_exit_code.txt"

if [ "$RC" -eq 139 ] || [ "$RC" -eq 134 ]; then
  capture_crashlogs
  stop_usb_watch
  log "SIGSEGV — abgebrochen"
  echo "verdict=phase2_aborted_sigsegv" >>"$OUTDIR/evaluation.txt"
  exit "$RC"
fi

log "API-Prozess beendet rc=$RC — beobachte ${OBSERVE_SEC}s"
usb_poll_once "before_observe"
run_irecovery_q "before_observe"
sleep "$OBSERVE_SEC"
usb_poll_once "after_observe"
run_irecovery_q "after_observe"

stop_usb_watch
evaluate_phase2

log "Phase 2 abgeschlossen"
cat "$OUTDIR/evaluation.txt"

# Trace stoppen falls aktiv
if [ -L "$OUTDIR/observation_trace_active" ]; then
  TRACE_DIR="$(readlink "$OUTDIR/observation_trace_active")"
  [ -d "$TRACE_DIR" ] && touch "$TRACE_DIR/STOP" && log "Trace gestoppt: $TRACE_DIR"
fi

exit "$RC"
