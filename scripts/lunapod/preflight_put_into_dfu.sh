#!/usr/bin/env bash
# preflight_put_into_dfu.sh — Rebuild + Preflight (notifications only), Crashlog bei SIGSEGV
set -uo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUTDIR="${1:-$ROOT/exports/put_into_dfu_runtime_20260711_181047}"
UDID="${2:-<REDACTED_DEVICE_ID>}"
BIN="$ROOT/tools/put_into_dfu_once"
MD_BIN="/Library/Apple/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
CRASH_SRC="${HOME}/Library/Logs/DiagnosticReports"
CRASH_DST="$OUTDIR/internal/crashlogs"
PREFLIGHT_OUT="$OUTDIR/phase1_preflight.txt"
LOG="$OUTDIR/orchestrator.log"

mkdir -p "$OUTDIR/internal" "$CRASH_DST"

log() { printf '[%s] %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$*" | tee -a "$LOG"; }

capture_crashlogs() {
  local since="$1"
  log "SIGSEGV erkannt — sichere Crashlogs seit $since"
  find "$CRASH_SRC" -maxdepth 1 -type f \( -name 'put_into_dfu_once*' -o -name 'put_into_dfu_once.*' \) -print 2>/dev/null | while read -r f; do
    if [ "$(uname)" = "Darwin" ]; then
      if [ "$f" -nt "$OUTDIR/.preflight_start_marker" ] 2>/dev/null || [ ! -f "$OUTDIR/.preflight_start_marker" ]; then
        cp -a "$f" "$CRASH_DST/" 2>/dev/null && log "Crashlog kopiert: $(basename "$f")"
      fi
    fi
  done
  # Fallback: neueste passende Reports der letzten 5 Minuten
  find "$CRASH_SRC" -maxdepth 1 -type f \( -name '*put_into_dfu*' -o -name 'put_into_dfu_once*' \) -mmin -5 -exec cp -a {} "$CRASH_DST/" \; 2>/dev/null || true
  ls -la "$CRASH_DST" 2>/dev/null | tee -a "$LOG" || true
  echo "sigsegv" > "$OUTDIR/phase1_exit_code.txt"
  echo "verdict=preflight_aborted_sigsegv" > "$OUTDIR/evaluation.txt"
}

usb_snapshot() {
  local label="$1"
  local out="$OUTDIR/internal/usb_${label}.txt"
  {
    echo "# USB snapshot $label $(date -u +%Y-%m-%dT%H:%M:%SZ)"
    ioreg -p IOUSB -l -w 0 2>/dev/null | awk '/+-o HomePod@/,/^  [^ ]/' || true
    if [ -x /opt/homebrew/bin/lsusb ]; then
      /opt/homebrew/bin/lsusb -v 2>/dev/null | awk '/Bus|idVendor|idProduct|iProduct|HomePod/' || true
    fi
    /usr/bin/devicectl list devices 2>/dev/null | rg -i 'HomePod|Focus' || true
  } >"$out" 2>&1
  echo "$out"
}

log "Preflight abschließen: Rebuild + notifications-only"
START_TS="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
touch -t "$(date -u +%Y%m%d%H%M.%S)" "$OUTDIR/.preflight_start_marker" 2>/dev/null || date -u +%s > "$OUTDIR/.preflight_start_marker"

clang -o "$BIN" "$ROOT/tools/put_into_dfu_once.c" "$MD_BIN" -framework CoreFoundation -ldl || { log "FEHLER: Build fehlgeschlagen"; exit 2; }
log "Build OK: $BIN"

USB_BEFORE="$(usb_snapshot before_preflight_rerun)"
log "USB before: $(awk -F'= ' '/"idProduct"/{printf "0x%04X", $2+0; exit}' "$USB_BEFORE" | xargs -I{} echo pid={})"

set +e
"$BIN" preflight "$UDID" 2>&1 | tee "$PREFLIGHT_OUT"
RC=${PIPESTATUS[0]}
set -e

echo "$RC" > "$OUTDIR/phase1_exit_code.txt"
log "Preflight exit code: $RC"

if [ "$RC" -eq 139 ] || [ "$RC" -eq 134 ] || [ "$RC" -eq 11 ]; then
  capture_crashlogs "$START_TS"
  log "ABBRUCH: SIGSEGV/SIGABRT — kein PutIntoDFU"
  exit "$RC"
fi

if [ "$RC" -ne 0 ] && [ "$RC" -ne 1 ]; then
  log "Preflight fehlgeschlagen (rc=$RC)"
  exit "$RC"
fi

# Preflight gilt als abgeschlossen wenn MRE+Lockdown protokolliert (rc 0/1)
if grep -q '^MODE\tpreflight$' "$PREFLIGHT_OUT" && grep -q '^MREPutIntoDFU_DLSYM' "$PREFLIGHT_OUT"; then
  log "Preflight abgeschlossen — DFU-BEFEHL BEREIT, NOCH NICHT GESENDET"
  if grep -q '^RESTORABLE_MATCH\tno$' "$PREFLIGHT_OUT"; then
    log "HINWEIS: Kein Restorable-Callback (Gerät bereits attached; Notifications nur bei Übergang)"
  fi
  exit 0
fi

log "Preflight unvollständig"
exit "$RC"
