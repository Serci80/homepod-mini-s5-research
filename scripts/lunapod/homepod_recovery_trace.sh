#!/usr/bin/env bash
# homepod_recovery_trace.sh — rein beobachtender Recovery-Trace für HomePod mini (AudioAccessory5,1)
#
# Erfasst USB-, CoreDevice- und Host-Framework-Logs vor/während/nach einem später
# separat ausgelösten offiziellen Recovery-Wechsel.
#
# SICHERHEIT:
#   - nur lesend / beobachtend
#   - keine Lockdown-/Recovery-/Restore-/DFU-Befehle
#   - keine Dateien am Gerät verändern
#   - devicectl nur: list devices, device info details (read-only)
#
# Usage:
#   ./scripts/homepod_recovery_trace.sh [DEVICE_NAME]
#
# Stoppen:
#   touch exports/recovery_trace_<timestamp>/STOP
#   oder Ctrl+C
#
# Nach „TRACE BEREIT“ Recovery-Wechsel separat auslösen, dann STOP setzen.
set -uo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DEVICE_NAME="${1:-<REDACTED_NAME>}"
TIMESTAMP="$(date -u +%Y%m%d_%H%M%S)"
OUTDIR="$ROOT/exports/recovery_trace_${TIMESTAMP}"
STOP_FILE="$OUTDIR/STOP"
INTERNAL_DIR="$OUTDIR/internal"
BEFORE_DIR="$OUTDIR/before"
AFTER_DIR="$OUTDIR/after"

LSUSB="${LSUSB:-/opt/homebrew/bin/lsusb}"
USB_POLL_SEC="${USB_POLL_SEC:-0.5}"
CD_POLL_SEC="${CD_POLL_SEC:-5}"
HEALTH_WAIT_SEC="${HEALTH_WAIT_SEC:-20}"
LOGGER_CHECK_SEC="${LOGGER_CHECK_SEC:-5}"

USB_TIMELINE="$OUTDIR/usb_timeline.txt"
CD_TIMELINE="$OUTDIR/coredevice_timeline.txt"
UNIFIED_LOG="$OUTDIR/unified_log.txt"
SUMMARY="$OUTDIR/summary.md"

declare -a LOGGER_NAMES=()
declare -a LOGGER_PIDS=()
SHUTDOWN_DONE=0
TRACE_READY=0

log_msg() {
  printf '[%s] %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$*"
}

redact_public() {
  sed -E \
    -e 's/[0-9]{15,}/[ECID_REDACTED]/g' \
    -e 's/0x[0-9A-Fa-f]{10,}/[ECID_REDACTED]/g' \
    -e 's/Serial Number[^:]*: [^[:space:]]+/Serial Number: [<YOUR_SERIAL>]/g' \
    -e 's/kUSBSerialNumberString[^=]*= [^;]+/kUSBSerialNumberString = [REDACTED]/g'
}

write_baseline_reference() {
  cat >"$OUTDIR/baseline_reference.md" <<'EOF'
# BootedOS-Baseline (Referenz)

Quelle: `docs/STARTING_STATE_AND_USB_IDS.md` §3.2 — AudioAccessory5,1, lokal bestätigt.

| Feld | Erwarteter BootedOS-Wert |
|------|--------------------------|
| Modell | HomePod mini |
| ProductType | AudioAccessory5,1 |
| CoreDevice State | available (paired) |
| USB VID:PID | 0x05AC:0x12B0 |
| USB Product | HomePod |
| USB bcdDevice | 0x0501 / 5.01 |
| USB-Version | 2.10 |
| Geschwindigkeit | High Speed / 480 Mbps |
| Konfiguration | Apple Mobile Device + NCM |
| Interfaces | Apple USB Multiplexor; NCM Control/Data (zweimal) |
| ECID (hex) | <REDACTED_DEVICE_ID> |
| Location ID | 0x01100000 |

Abweichungen (fehlendes NCM/Multiplexor, anderer PID/Product) deuten auf Mode-Wechsel hin.
EOF
}

extract_usb_summary() {
  local block vid pid prod loc mux ncm1 ncm2 ecid serial ifaces
  block="$(ioreg -p IOUSB -l -w 0 2>/dev/null | awk '/\\+-o HomePod@/,/^  [^ ]/' || true)"
  if [ -z "$block" ]; then
    block="$(ioreg -p IOUSB -l -w 0 2>/dev/null | awk '/"USB Product Name" = "HomePod"/{found=1} found{print} /^\}/{if(found) exit}' || true)"
  fi
  vid="$(printf '%s\n' "$block" | awk -F'= ' '/"idVendor"/{gsub(/;/,"",$2); printf "0x%04X", $2+0; exit}')"
  pid="$(printf '%s\n' "$block" | awk -F'= ' '/"idProduct"/{gsub(/;/,"",$2); printf "0x%04X", $2+0; exit}')"
  prod="$(printf '%s\n' "$block" | awk -F'"' '/"USB Product Name"/{print $4; exit}')"
  loc="$(printf '%s\n' "$block" | awk -F'= ' '/"locationID"/{gsub(/;/,"",$2); printf "0x%08X", $2+0; exit}')"
  serial="$(printf '%s\n' "$block" | awk -F'"' '/"kUSBSerialNumberString"/{print $4; exit}')"
  ecid="$(printf '%s\n' "$block" | awk -F'"' '/"kUSBSerialNumberString"/{print $4; exit}')"
  if printf '%s\n' "$block" | grep -q 'Apple USB Multiplexor'; then mux=yes; else mux=no; fi
  ncm1="$(printf '%s\n' "$block" | grep -c 'NCM Control' || true)"
  ncm2="$(printf '%s\n' "$block" | grep -c 'NCM Data' || true)"
  ifaces="mux=${mux};ncm_ctrl=${ncm1};ncm_data=${ncm2}"
  printf 'present=%s vid=%s pid=%s product=%s location=%s interfaces=%s\n' \
    "$([ -n "$vid" ] && echo yes || echo no)" \
    "${vid:-na}" "${pid:-na}" "${prod:-na}" "${loc:-na}" "$ifaces"
  {
    printf 'ts=%s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    printf 'vid=%s pid=%s product=%s location=%s interfaces=%s\n' "${vid:-na}" "${pid:-na}" "${prod:-na}" "${loc:-na}" "$ifaces"
    [ -n "$serial" ] && printf 'serial=%s\n' "$serial"
    [ -n "$ecid" ] && printf 'ecid_hint=%s\n' "$ecid"
  } >>"$INTERNAL_DIR/usb_ids.log" 2>/dev/null || true
}

capture_snapshot() {
  local phase="$1" dest="$2"
  mkdir -p "$dest"
  log_msg "Snapshot: $phase → $dest"

  ioreg -a -p IOUSB >"$dest/ioreg_IOUSB.plist" 2>"$dest/ioreg.err" || true
  ioreg -p IOUSB -l -w 0 >"$dest/ioreg_IOUSB_text.txt" 2>>"$dest/ioreg.err" || true
  extract_usb_summary >"$dest/usb_summary.txt"

  if [ -x "$LSUSB" ]; then
    "$LSUSB" -v >"$dest/lsusb_v.txt" 2>"$dest/lsusb.err" || true
  else
    echo "lsusb not found ($LSUSB)" >"$dest/lsusb_v.txt"
  fi

  xcrun devicectl list devices >"$dest/devicectl_list.txt" 2>"$dest/devicectl.err" || true
  xcrun devicectl device info details --device "$DEVICE_NAME" >"$dest/devicectl_details.txt" 2>>"$dest/devicectl.err" || true

  {
    echo "# Prozesse — MobileDevice / AMP / CoreDevice"
    date -u
    ps auxww | grep -E '[A]MPDevicesAgent|[A]MPDeviceDiscoveryAgent|[U]SBMux|[Mm]obileDevice|[Cc]oreDevice|[Dd]eviceSupport|[U]serEventAgent.*usbmux' || true
  } >"$dest/processes.txt"

  awk '/\\+-o HomePod@/,/^  [^ ]/' "$dest/ioreg_IOUSB_text.txt" 2>/dev/null | redact_public >"$dest/ioreg_homepod_redacted.txt" || true
}

register_logger() {
  local name="$1" pid="$2"
  LOGGER_NAMES+=("$name")
  LOGGER_PIDS+=("$pid")
  printf '%s\t%s\n' "$name" "$pid" >>"$OUTDIR/logger_pids.txt"
}

all_loggers_alive() {
  local i pid name
  for i in "${!LOGGER_PIDS[@]}"; do
    pid="${LOGGER_PIDS[$i]}"
    name="${LOGGER_NAMES[$i]}"
    if ! kill -0 "$pid" 2>/dev/null; then
      log_msg "FEHLER: Logger abgestürzt: $name (PID $pid)"
      return 1
    fi
  done
  return 0
}

start_loggers() {
  : >"$UNIFIED_LOG"
  : >"$USB_TIMELINE"
  : >"$CD_TIMELINE"
  : >"$OUTDIR/logger_pids.txt"

  # Unified system log — relevante Prozesse/Keywords
  (
    log stream --style syslog --level debug \
      --predicate '(process == "AMPDevicesAgent") || (process == "AMPDeviceDiscoveryAgent") || (process == "usbmuxd") || (process == "MobileDeviceUpdater") || (process CONTAINS "lockdown") || (eventMessage CONTAINS[c] "EnterRecovery") || (eventMessage CONTAINS[c] "Recovery mode device connected") || (eventMessage CONTAINS[c] "WaitingForRecoveryModeAppearance") || (eventMessage CONTAINS[c] "AMBootedModeDevice") || (eventMessage CONTAINS[c] "AMRecoveryModeDevice") || (eventMessage CONTAINS[c] "AMDFUModeDevice") || (eventMessage CONTAINS[c] "AMRestoreModeDevice") || (eventMessage CONTAINS[c] "Restore error") || (eventMessage CONTAINS[c] "TransitionTimeout") || (eventMessage CONTAINS[c] "Gave up waiting")' \
      2>/dev/null | while IFS= read -r line; do
        ts="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
        printf '%s %s\n' "$ts" "$line" | redact_public
      done
  ) >>"$UNIFIED_LOG" &
  register_logger "unified_log_stream" $!

  # USB poll / attach-detach timeline
  (
    prev_key=""
    prev_present=""
    while [ ! -f "$STOP_FILE" ]; do
      ts="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
      summary="$(extract_usb_summary 2>/dev/null || echo 'present=no')"
      key="$(printf '%s' "$summary" | tr -d '\n')"
      present="$(printf '%s' "$summary" | awk '{print $1}')"
      if [ "$key" != "$prev_key" ]; then
        event="CHANGE"
        if [ "$prev_present" = "present=yes" ] && [ "$present" = "present=no" ]; then event="DETACH"; fi
        if [ "$prev_present" = "present=no" ] && [ "$present" = "present=yes" ]; then event="ATTACH"; fi
        if [ -z "$prev_key" ]; then event="INITIAL"; fi
        printf '%s event=%s %s\n' "$ts" "$event" "$summary" | redact_public >>"$USB_TIMELINE"
        prev_key="$key"
      fi
      prev_present="$present"
      sleep "$USB_POLL_SEC"
    done
  ) &
  register_logger "usb_poll" $!

  # CoreDevice state poll (read-only)
  (
    prev=""
    while [ ! -f "$STOP_FILE" ]; do
      ts="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
      line="$(xcrun devicectl list devices 2>/dev/null | grep -E "${DEVICE_NAME}|AudioAccessory5,1" | head -1 || echo 'device_not_listed')"
      line_redacted="$(printf '%s' "$line" | redact_public)"
      if [ "$line_redacted" != "$prev" ]; then
        printf '%s CHANGE %s\n' "$ts" "$line_redacted" >>"$CD_TIMELINE"
        prev="$line_redacted"
      else
        printf '%s SAME %s\n' "$ts" "$line_redacted" >>"$CD_TIMELINE"
      fi
      sleep "$CD_POLL_SEC"
    done
  ) &
  register_logger "coredevice_poll" $!
}

health_check_loggers() {
  log_msg "Logger-PIDs:"
  local i
  for i in "${!LOGGER_PIDS[@]}"; do
    printf '  - %s: %d\n' "${LOGGER_NAMES[$i]}" "${LOGGER_PIDS[$i]}"
  done

  log_msg "Warte ${HEALTH_WAIT_SEC}s auf Logger-Stabilität…"
  sleep "$HEALTH_WAIT_SEC"

  if ! all_loggers_alive; then
    log_msg "ABBRUCH: Logger nicht stabil nach ${HEALTH_WAIT_SEC}s."
    exit 1
  fi
  log_msg "Health-Check OK — alle Logger laufen."
}

monitor_until_stop() {
  log_msg "Überwachung aktiv. STOP: touch $(basename "$OUTDIR")/STOP"
  while [ ! -f "$STOP_FILE" ]; do
    if ! all_loggers_alive; then
      log_msg "ABBRUCH: Logger während Überwachung abgestürzt."
      exit 1
    fi
    sleep "$LOGGER_CHECK_SEC"
  done
  log_msg "STOP-Datei erkannt."
}

stop_loggers() {
  local pid
  for pid in "${LOGGER_PIDS[@]}"; do
    kill "$pid" 2>/dev/null || true
  done
  sleep 1
  for pid in "${LOGGER_PIDS[@]}"; do
    kill -9 "$pid" 2>/dev/null || true
  done
}

generate_usb_diff() {
  local diff_file="$OUTDIR/usb_before_after_diff.txt"
  {
    echo "# USB Vorher/Nachher-Diff"
    echo "Generated: $(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo
    echo "## usb_summary.txt"
    diff -u "$BEFORE_DIR/usb_summary.txt" "$AFTER_DIR/usb_summary.txt" 2>/dev/null || echo "(kein Diff oder Datei fehlt)"
    echo
    echo "## ioreg HomePod (redacted, Auszug)"
    diff -u "$BEFORE_DIR/ioreg_homepod_redacted.txt" "$AFTER_DIR/ioreg_homepod_redacted.txt" 2>/dev/null | head -200 || echo "(kein Diff)"
    echo
    echo "## Neue/geänderte VID:PID (Apple 0x05AC)"
    echo "--- before ---"
    grep -E 'idVendor|idProduct|USB Product Name|Multiplexor|NCM' "$BEFORE_DIR/ioreg_IOUSB_text.txt" 2>/dev/null | redact_public | head -40 || true
    echo "--- after ---"
    grep -E 'idVendor|idProduct|USB Product Name|Multiplexor|NCM' "$AFTER_DIR/ioreg_IOUSB_text.txt" 2>/dev/null | redact_public | head -40 || true
  } >"$diff_file"
}

analyze_interfaces() {
  local phase="$1" file="$2"
  local block mux ncm
  block="$(cat "$file/ioreg_IOUSB_text.txt" 2>/dev/null || true)"
  if echo "$block" | grep -q 'Apple USB Multiplexor'; then mux=yes; else mux=no; fi
  if echo "$block" | grep -q 'NCM Control'; then ncm=yes; else ncm=no; fi
  printf 'multiplexor=%s ncm=%s\n' "$mux" "$ncm"
}

generate_summary() {
  local before_ifs after_ifs before_ecid after_ecid ecid_same mux_ncm_note
  before_ifs="$(analyze_interfaces before "$BEFORE_DIR")"
  after_ifs="$(analyze_interfaces after "$AFTER_DIR")"

  before_ecid="$(grep -E '^ecid_hint=' "$INTERNAL_DIR/usb_ids.log" 2>/dev/null | head -1 | cut -d= -f2- || true)"
  after_ecid="$(grep -E '^ecid_hint=' "$INTERNAL_DIR/usb_ids.log" 2>/dev/null | tail -1 | cut -d= -f2- || true)"
  if [ -n "$before_ecid" ] && [ -n "$after_ecid" ] && [ "$before_ecid" = "$after_ecid" ]; then
    ecid_same="ja (intern)"
  elif [ -z "$before_ecid" ] || [ -z "$after_ecid" ]; then
    ecid_same="unbekannt"
  else
    ecid_same="nein (intern)"
  fi

  if echo "$before_ifs" | grep -q 'multiplexor=yes' && echo "$after_ifs" | grep -q 'multiplexor=no'; then
    mux_ncm_note="Multiplexor verschwunden"
  elif echo "$before_ifs" | grep -q 'ncm=yes' && echo "$after_ifs" | grep -q 'ncm=no'; then
    mux_ncm_note="NCM verschwunden"
  elif echo "$before_ifs" = "$after_ifs"; then
    mux_ncm_note="unverändert"
  else
    mux_ncm_note="geändert — siehe Diff"
  fi

  {
    cat <<EOF
# Recovery-Trace — Zusammenfassung

**Gerät:** ${DEVICE_NAME} (HomePod mini / AudioAccessory5,1)  
**Trace-Ordner:** \`exports/recovery_trace_${TIMESTAMP}/\`  
**Erstellt:** $(date -u +%Y-%m-%dT%H:%M:%SZ)  
**Modus:** rein beobachtend — kein Recovery-/Restore-Befehl durch dieses Skript

## BootedOS-Baseline

Siehe \`baseline_reference.md\` und \`docs/STARTING_STATE_AND_USB_IDS.md\` §3.2.

## Interface-Analyse

| Phase | Multiplexor/NCM |
|-------|-----------------|
| before | ${before_ifs} |
| after | ${after_ifs} |
| Bewertung | ${mux_ncm_note} |

## ECID-Konsistenz (nur intern)

Vergleich in \`internal/usb_ids.log\` — öffentliche Tabellen: **${ecid_same}**

## Zeitlinie

| Zeitpunkt | Zustand | VID:PID | Produkt | Interfaces | ECID gleich? | Quelle |
|-----------|---------|---------|---------|------------|--------------|--------|
EOF

    # Before row
    while read -r line; do
      vidpid="$(printf '%s' "$line" | sed -n 's/.*vid=\([^ ]*\).*pid=\([^ ]*\).*/\1:\2/p')"
      prod="$(printf '%s' "$line" | sed -n 's/.*product=\([^ ]*\).*/\1/p')"
      ifs="$(printf '%s' "$line" | sed -n 's/.*interfaces=\([^ ]*\).*/\1/p')"
      printf '| before | BootedOS (Snapshot) | %s | %s | %s | %s | ioreg snapshot |\n' \
        "${vidpid:-na}" "${prod:-na}" "${ifs:-na}" "${ecid_same}"
    done < <(awk 'NF' "$BEFORE_DIR/usb_summary.txt" 2>/dev/null)

    # USB timeline events
    while IFS= read -r line; do
      ts="$(printf '%s' "$line" | awk '{print $1}')"
      ev="$(printf '%s' "$line" | sed -n 's/.*event=\([^ ]*\).*/\1/p')"
      vidpid="$(printf '%s' "$line" | sed -n 's/.*vid=\([^ ]*\).*pid=\([^ ]*\).*/\1:\2/p')"
      prod="$(printf '%s' "$line" | sed -n 's/.*product=\([^ ]*\).*/\1/p')"
      ifs="$(printf '%s' "$line" | sed -n 's/.*interfaces=\([^ ]*\).*/\1/p')"
      printf '| %s | USB %s | %s | %s | %s | %s | usb_timeline.txt |\n' \
        "$ts" "$ev" "${vidpid:-na}" "${prod:-na}" "${ifs:-na}" "${ecid_same}"
    done < <(grep -E 'event=(ATTACH|DETACH|CHANGE|INITIAL)' "$USB_TIMELINE" 2>/dev/null || true)

    # After row
    while read -r line; do
      vidpid="$(printf '%s' "$line" | sed -n 's/.*vid=\([^ ]*\).*pid=\([^ ]*\).*/\1:\2/p')"
      prod="$(printf '%s' "$line" | sed -n 's/.*product=\([^ ]*\).*/\1/p')"
      ifs="$(printf '%s' "$line" | sed -n 's/.*interfaces=\([^ ]*\).*/\1/p')"
      printf '| after | Post-STOP Snapshot | %s | %s | %s | %s | ioreg snapshot |\n' \
        "${vidpid:-na}" "${prod:-na}" "${ifs:-na}" "${ecid_same}"
    done < <(awk 'NF' "$AFTER_DIR/usb_summary.txt" 2>/dev/null)

    # CoreDevice changes
    while IFS= read -r line; do
      ts="$(printf '%s' "$line" | awk '{print $1}')"
      state="$(printf '%s' "$line" | sed 's/^[^ ]* CHANGE //')"
      printf '| %s | CoreDevice | — | %s | — | %s | coredevice_timeline.txt |\n' \
        "$ts" "$(printf '%.80s' "$state")" "${ecid_same}"
    done < <(grep ' CHANGE ' "$CD_TIMELINE" 2>/dev/null || true)

    echo
    echo "## Attach-/Detach-Ereignisse (Auszug)"
    echo
    grep -E 'event=(ATTACH|DETACH)' "$USB_TIMELINE" 2>/dev/null | redact_public || echo "(keine Attach/Detach-Ereignisse)"

    echo
    echo "## PID/Product-Änderungen"
    echo
    before_pid="$(awk '{print $3}' "$BEFORE_DIR/usb_summary.txt" 2>/dev/null | sed -n 's/pid=//p')"
    after_pid="$(awk '{print $3}' "$AFTER_DIR/usb_summary.txt" 2>/dev/null | sed -n 's/pid=//p')"
    before_prod="$(awk '{print $4}' "$BEFORE_DIR/usb_summary.txt" 2>/dev/null | sed -n 's/product=//p')"
    after_prod="$(awk '{print $4}' "$AFTER_DIR/usb_summary.txt" 2>/dev/null | sed -n 's/product=//p')"
    if [ "$before_pid" != "$after_pid" ]; then
      echo "- **PID geändert:** ${before_pid:-na} → ${after_pid:-na}"
    else
      echo "- PID unverändert: ${before_pid:-na}"
    fi
    if [ "$before_prod" != "$after_prod" ]; then
      echo "- **Product String geändert:** ${before_prod:-na} → ${after_prod:-na}"
    else
      echo "- Product String unverändert: ${before_prod:-na}"
    fi

    cat <<EOF

## Log-Highlights (Keywords)

EOF
    grep -E 'EnterRecovery|Recovery mode device connected|WaitingForRecoveryModeAppearance|AMBootedModeDevice|AMRecoveryModeDevice|AMDFUModeDevice|AMRestoreModeDevice|Restore error|TransitionTimeout|Gave up waiting|Entering recovery mode|Failed to put booted OS' \
      "$UNIFIED_LOG" 2>/dev/null | redact_public | tail -80 || echo "(keine Treffer)"

    cat <<EOF

## Dateien

| Datei | Inhalt |
|-------|--------|
| \`before/\` | Vorher-Snapshot |
| \`after/\` | Nachher-Snapshot |
| \`usb_timeline.txt\` | USB Attach/Detach/Change (ECID redacted) |
| \`coredevice_timeline.txt\` | CoreDevice-Zustandspoll |
| \`unified_log.txt\` | Unified Log Stream (redacted) |
| \`usb_before_after_diff.txt\` | USB/ioreg Diff |
| \`internal/usb_ids.log\` | ECID/Serial **nur intern** |

## Hinweis

Dieses Skript löst **keinen** Recovery-Wechsel aus. Recovery separat starten, dann \`STOP\` setzen.
EOF
  } >"$SUMMARY"
}

shutdown_trace() {
  [ "$SHUTDOWN_DONE" -eq 1 ] && return 0
  SHUTDOWN_DONE=1
  log_msg "Shutdown…"
  touch "$STOP_FILE" 2>/dev/null || true
  stop_loggers
  capture_snapshot "after" "$AFTER_DIR"
  generate_usb_diff
  generate_summary
  log_msg "Fertig: $OUTDIR"
  log_msg "summary.md → $SUMMARY"
}

trap 'shutdown_trace; exit 0' INT TERM

main() {
  mkdir -p "$OUTDIR" "$INTERNAL_DIR" "$BEFORE_DIR" "$AFTER_DIR"
  write_baseline_reference

  cat >"$OUTDIR/README.txt" <<EOF
HomePod Recovery Trace (beobachtend)
=====================================
Device: ${DEVICE_NAME}
Started: $(date -u +%Y-%m-%dT%H:%M:%SZ)

1. Skript startet Vorher-Snapshot + Logger
2. Nach Health-Check: TRACE BEREIT
3. Dann separat offiziellen Recovery-Wechsel auslösen (NICHT durch dieses Skript)
4. Stoppen: touch ${STOP_FILE##*/}  (im Ordner $(basename "$OUTDIR"))
   oder Ctrl+C

Keine Recovery-/Restore-/DFU-Befehle durch dieses Skript.
EOF

  log_msg "Recovery-Trace → $OUTDIR"
  capture_snapshot "before" "$BEFORE_DIR"
  start_loggers

  if ! all_loggers_alive; then
    log_msg "ABBRUCH: Logger startete nicht."
    exit 1
  fi

  health_check_loggers
  TRACE_READY=1

  echo
  echo "════════════════════════════════════════════════════════════"
  echo " TRACE BEREIT"
  echo "════════════════════════════════════════════════════════════"
  echo " Ordner:    $OUTDIR"
  echo " Gerät:     $DEVICE_NAME"
  echo " Logger:    ${#LOGGER_PIDS[@]} Prozesse aktiv (siehe logger_pids.txt)"
  echo
  echo " Nächster Schritt (manuell, separat):"
  echo "   Offiziellen Recovery-Wechsel am HomePod auslösen"
  echo "   (Finder/Apple Devices o.ä. — NICHT durch dieses Skript)"
  echo
  echo " Beenden nach Beobachtung:"
  echo "   touch $STOP_FILE"
  echo "   oder Ctrl+C"
  echo
  echo " Warte auf ausdrückliche Freigabe / Recovery-Aktion durch Sie…"
  echo "════════════════════════════════════════════════════════════"
  echo

  monitor_until_stop
  shutdown_trace
}

main "$@"
