#!/usr/bin/env bash
# homepod_put_into_dfu_runtime_test.sh
#
# Phase 1 (default): Trace + Preflight (MRE-Check, BootedOS), DFU-BEFEHL BEREIT
# Phase 2 (--send-only OUTDIR): genau ein AMRestorableDevicePutIntoDFU, 120s Beobachtung
#
# Usage:
#   ./scripts/homepod_put_into_dfu_runtime_test.sh [UDID]
#   ./scripts/homepod_put_into_dfu_runtime_test.sh --send-only exports/put_into_dfu_runtime_YYYYMMDD_HHMMSS [UDID]
#
set -uo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SEND_ONLY=0
CONTINUE_DIR=""
UDID=""

for arg in "$@"; do
  case "$arg" in
    --send-only)
      SEND_ONLY=1
      ;;
    --help|-h)
      echo "Usage: $0 [--send-only OUTDIR] [UDID]"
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
  OUTDIR="$ROOT/exports/put_into_dfu_runtime_${TIMESTAMP}"
  mkdir -p "$OUTDIR/internal"
fi

BIN="$ROOT/tools/put_into_dfu_once"
MD_BIN="/Library/Apple/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
TRACE_DEVICE="${TRACE_DEVICE:-HomePod}"
OBSERVE_SEC="${OBSERVE_SEC:-120}"
DOC="$ROOT/docs/DFU_PUTINTO_RUNTIME_TEST.md"
LSUSB="${LSUSB:-/opt/homebrew/bin/lsusb}"

log() { printf '[%s] %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$*" | tee -a "$OUTDIR/orchestrator.log"; }

usb_snapshot() {
  local label="$1"
  local out="$OUTDIR/internal/usb_${label}.txt"
  {
    echo "# USB snapshot $label $(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo "## ioreg"
    ioreg -p IOUSB -l -w 0 2>/dev/null | awk '/\+-o HomePod@/,/^  [^ ]/' || ioreg -p IOUSB -l -w 0 2>/dev/null | awk '/"USB Product Name"/{p=1} p{print} /^\}/{if(p) exit}'
    echo "## lsusb"
    if [ -x "$LSUSB" ]; then "$LSUSB" -v 2>/dev/null | awk '/Bus|idVendor|idProduct|iProduct|bcdDevice|bDeviceProtocol|bInterfaceClass|iInterface|HomePod|Recovery|Apple Mobile/' || true; fi
    echo "## devicectl"
    /usr/bin/devicectl list devices 2>/dev/null | rg -i 'HomePod|Focus' || true
  } >"$out" 2>&1
  echo "$out"
}

parse_usb_summary() {
  local f="$1"
  local vid pid prod
  vid="$(awk -F'= ' '/"idVendor"/{gsub(/;/,"",$2); printf "0x%04X", $2+0; exit}' "$f")"
  pid="$(awk -F'= ' '/"idProduct"/{gsub(/;/,"",$2); printf "0x%04X", $2+0; exit}' "$f")"
  prod="$(awk -F'"' '/"USB Product Name"/{print $4; exit}' "$f")"
  echo "vid=${vid:-?} pid=${pid:-?} product=${prod:-?}"
}

build_probe() {
  log "Baue put_into_dfu_once…"
  clang -o "$BIN" "$ROOT/tools/put_into_dfu_once.c" "$MD_BIN" -framework CoreFoundation -ldl
}

start_trace() {
  log "Starte beobachtenden Trace (Hintergrund)…"
  (
    export HEALTH_WAIT_SEC=20
    "$ROOT/scripts/homepod_recovery_trace.sh" "$TRACE_DEVICE"
  ) >"$OUTDIR/trace_stdout.log" 2>&1 &
  echo "$!" >"$OUTDIR/trace_wrapper.pid"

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
  ln -sfn "$TRACE_DIR" "$OUTDIR/observation_trace_active"
  log "Trace aktiv: $TRACE_DIR"
  [ -f "$TRACE_DIR/logger_pids.txt" ] && cat "$TRACE_DIR/logger_pids.txt" | tee -a "$OUTDIR/orchestrator.log"
}

run_preflight() {
  log "Preflight: Restorable-Gerät + MRE-Runtime…"
  USB_BEFORE="$(usb_snapshot before_preflight)"
  log "USB before: $(parse_usb_summary "$USB_BEFORE")"
  local args=(preflight)
  [ -n "$UDID" ] && args+=("$UDID")
  "$BIN" "${args[@]}" | tee "$OUTDIR/phase1_preflight.txt"
  local rc=${PIPESTATUS[0]}
  echo "$rc" >"$OUTDIR/phase1_exit_code.txt"

  if ! grep -q 'pid=0x12B0' <<<"$(parse_usb_summary "$USB_BEFORE")" && \
     ! grep -q 'idProduct.*0x12b0' "$USB_BEFORE"; then
    log "WARN: BootedOS PID 0x12B0 nicht eindeutig in USB-Snapshot"
  fi
  return 0
}

run_send_once() {
  log "Phase 2: genau ein AMRestorableDevicePutIntoDFU…"
  USB_BEFORE="$(usb_snapshot before_putintodfu)"
  log "USB unmittelbar vor Call: $(parse_usb_summary "$USB_BEFORE")"

  local args=(send-once)
  [ -n "$UDID" ] && args+=("$UDID")
  "$BIN" "${args[@]}" | tee "$OUTDIR/phase2_put_into_dfu.txt"
  local rc=${PIPESTATUS[0]}
  echo "$rc" >"$OUTDIR/phase2_exit_code.txt"
  log "PutIntoDFU API rc=$rc"

  log "Beobachte ${OBSERVE_SEC}s — keine weiteren APIs…"
  sleep "$OBSERVE_SEC"

  USB_AFTER="$(usb_snapshot after_observe)"
  log "USB nach Beobachtung: $(parse_usb_summary "$USB_AFTER")"
}

evaluate_result() {
  local api_rc put_sent mre_null before_pid after_pid eval verdict
  api_rc="$(cat "$OUTDIR/phase2_exit_code.txt" 2>/dev/null || echo na)"
  put_sent="$(grep '^PUT_INTO_DFU_SENT' "$OUTDIR/phase2_put_into_dfu.txt" 2>/dev/null | awk '{print $2}' || echo no)"
  mre_null="$(grep -E '^MREPutIntoDFU_(WEAK_IMPORT|DLSYM)' "$OUTDIR/phase1_preflight.txt" 2>/dev/null | awk '{print $2}' | head -1 || echo unknown)"
  before_pid="$(parse_usb_summary "$OUTDIR/internal/usb_before_putintodfu.txt" 2>/dev/null | sed -n 's/.*pid=\([^ ]*\).*/\1/p')"
  after_pid="$(parse_usb_summary "$OUTDIR/internal/usb_after_observe.txt" 2>/dev/null | sed -n 's/.*pid=\([^ ]*\).*/\1/p')"

  if [ "$put_sent" != "yes" ]; then
    verdict="aborted_before_send"
  elif [ "$mre_null" = "NULL" ] && [ "$before_pid" = "0x12B0" ] && [ "$after_pid" = "0x12B0" ]; then
    verdict="confirmed_no_op_bootedos_unchanged"
  elif [ "$after_pid" != "$before_pid" ] && [ "$after_pid" != "0x12B0" ] && [ "$after_pid" != "?" ]; then
    verdict="usb_mode_change_observed_needs_classification"
  elif [ "$api_rc" = "0" ] && [ "$after_pid" = "0x12B0" ]; then
    verdict="rc_zero_but_bootedos_unchanged_not_dfu"
  else
    verdict="inconclusive"
  fi

  cat >"$OUTDIR/evaluation.txt" <<EOF
api_exit_code=$api_rc
put_into_dfu_sent=$put_sent
mre_weak_import=$mre_null
usb_pid_before=$before_pid
usb_pid_after=$after_pid
verdict=$verdict
note=rc_zero_alone_is_not_dfu_proof
EOF
  eval="$verdict"
}

write_doc() {
  local phase="$1"
  local mre_state usb_before usb_after verdict
  mre_state="$(grep '^MREPutIntoDFU_WEAK_IMPORT' "$OUTDIR/phase1_preflight.txt" 2>/dev/null | awk '{print $2}' || echo n/a)"
  usb_before="$(parse_usb_summary "$OUTDIR/internal/usb_before_preflight.txt" 2>/dev/null || echo n/a)"
  verdict="$(grep '^verdict=' "$OUTDIR/evaluation.txt" 2>/dev/null | cut -d= -f2- || echo pending)"

  cat >"$DOC" <<EOF
# AMRestorableDevicePutIntoDFU — Laufzeittest

**Phase:** $phase  
**Ordner:** \`$(basename "$OUTDIR")\`  
**Zeit:** $(date -u +%Y-%m-%dT%H:%M:%SZ)  
**Gerät:** HomePod mini \`AudioAccessory5,1\`  
**Trace:** ${TRACE_DIR:-${OUTDIR}/observation_trace_active}

## Ausgangszustand

- BootedOS erwartet: \`0x05AC:0x12B0\`
- Recovery dokumentiert: \`0x05AC:0x1281\`
- RestoreOS dokumentiert: \`0x05AC:0x12AC\`

## Phase 1 — Preflight

| Prüfpunkt | Ergebnis |
|-----------|----------|
| USB vor Preflight | $usb_before |
| MRE weak import | $mre_state |
| PutIntoDFU gesendet | nein |

Quelle: \`phase1_preflight.txt\`

## Phase 2 — PutIntoDFU (nur nach Freigabe)

| Artefakt | Pfad |
|----------|------|
| API-Log | \`phase2_put_into_dfu.txt\` |
| Exit code | \`phase2_exit_code.txt\` |
| USB vor Call | \`internal/usb_before_putintodfu.txt\` |
| USB nach 120s | \`internal/usb_after_observe.txt\` |
| Bewertung | \`evaluation.txt\` |

**Verdict:** $verdict

## Bewertungsregeln

1. Rückgabewert \`0\` allein ist **kein** DFU-Beweis.
2. DFU nur bestätigt bei neuer Enumeration + eindeutiger DFU-Erkennung.
3. Bleibt \`0x12B0\` unverändert → bestätigtes **No-Op** (erwartet wenn MRE NULL).

## Trace

- \`observation_trace_active/usb_timeline.txt\`
- \`observation_trace_active/unified_log.txt\`
- \`observation_trace_active/coredevice_timeline.txt\`

EOF
}

main() {
  build_probe

  if [ "$SEND_ONLY" -eq 1 ]; then
    [ -d "$OUTDIR" ] || { log "OUTDIR fehlt"; exit 1; }
    if [ -L "$OUTDIR/observation_trace_active" ]; then
      TRACE_DIR="$(readlink "$OUTDIR/observation_trace_active")"
    fi
    [ -n "${TRACE_DIR:-}" ] && [ -d "$TRACE_DIR" ] || { log "Kein aktiver Trace"; exit 1; }

    echo
    echo "════════════════════════════════════════════════════════════"
    echo " DFU-BEFEHL WIRD JETZT GESENDET (Freigabe --send-only)"
    echo "════════════════════════════════════════════════════════════"
    echo

    run_send_once
    evaluate_result
    write_doc "Phase 2 abgeschlossen"
    log "Fertig. Trace stoppen: touch ${TRACE_DIR}/STOP"
    cat "$OUTDIR/evaluation.txt"
    return
  fi

  start_trace
  run_preflight
  write_doc "Phase 1 — wartet auf Freigabe"

  echo
  echo "════════════════════════════════════════════════════════════"
  echo " DFU-BEFEHL BEREIT — NOCH NICHT GESENDET"
  echo "════════════════════════════════════════════════════════════"
  echo " Ordner:    $OUTDIR"
  echo " Trace:     $TRACE_DIR"
  echo " Preflight: $OUTDIR/phase1_preflight.txt"
  echo " Doku:      $DOC"
  echo
  echo " Freigabe für genau einen PutIntoDFU-Call:"
  echo "   $0 --send-only $OUTDIR ${UDID:+$UDID}"
  echo "════════════════════════════════════════════════════════════"
  echo
  log "Warte auf ausdrückliche Nutzerfreigabe."
}

main
