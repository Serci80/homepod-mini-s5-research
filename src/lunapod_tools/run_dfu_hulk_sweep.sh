#!/bin/bash
# run_dfu_hulk_sweep.sh — Interactive Operator Mode (default) or AUTOMATED=1 fast path.
# Hardware profile: single_usb_c (Mac Strom+Daten) or split_power_data (Netzteil + USB).
# No Restore, no firmware, no exploits, no RP2350.
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="$ROOT/logs/dfu_hulk_sweep/$STAMP"
SNAPDIR="$LOGDIR/snapshots"
EXPORTDIR="$ROOT/exports/homepod_dfu_hulk_sweep"
WATCH="$ROOT/tools/watch_homepod_usb_mode.sh"
mkdir -p "$LOGDIR" "$SNAPDIR" "$EXPORTDIR"
exec > >(tee "$LOGDIR/sweep.stdout.txt") 2>&1

BASELINE_PID="0x12b0"
NEW_STATE=0
SKIPPED_COUNT=0
RAN_COUNT=0
WATCH_INTERVAL="${WATCH_INTERVAL:-0.2}"
HARDWARE_MODE="${HARDWARE_MODE:-}"
HW_LABEL=""
POW_OFF=""
POW_ON=""
SKIP_TESTS=""

draw_box() {
  local title="$1"
  shift
  echo ""
  echo "===================================="
  echo "TEST $title"
  while [ $# -gt 0 ]; do
    echo "$1"
    shift
  done
  echo ""
  echo "Bereit? ENTER drücken."
  echo "===================================="
}

wait_enter() {
  if [ "${AUTOMATED:-0}" = "1" ]; then
    echo "[AUTOMATED=1] ENTER übersprungen"
    return 0
  fi
  read -r _ </dev/tty
}

detect_hardware_mode() {
  if [ -n "$HARDWARE_MODE" ]; then
    case "$HARDWARE_MODE" in
      single_usb_c|split_power_data) ;;
      *)
        echo "FEHLER: HARDWARE_MODE=$HARDWARE_MODE (erlaubt: single_usb_c, split_power_data)"
        exit 1
        ;;
    esac
    return 0
  fi

  if [ "${AUTOMATED:-0}" = "1" ]; then
    HARDWARE_MODE="${HARDWARE_MODE_DEFAULT:-single_usb_c}"
    echo "HARDWARE_MODE=$HARDWARE_MODE (AUTOMATED, Default)"
    return 0
  fi

  echo ""
  echo "Hardware-Aufbau erkennen:"
  echo "  1) Single USB-C — Mac liefert Strom UND Daten (kein separates Netzteil)"
  echo "  2) Getrennt — Netzteil/Stromversorgung + separater USB-Datenpfad"
  echo ""
  printf "Auswahl [1]: "
  read -r choice </dev/tty
  case "${choice:-1}" in
    1|single|single_usb_c) HARDWARE_MODE=single_usb_c ;;
    2|split|split_power_data) HARDWARE_MODE=split_power_data ;;
    *)
      echo "Ungültige Auswahl, verwende single_usb_c"
      HARDWARE_MODE=single_usb_c
      ;;
  esac
}

apply_hardware_profile() {
  case "$HARDWARE_MODE" in
    single_usb_c)
      HW_LABEL="Single USB-C (Power + Data)"
      POW_OFF="USB-C Kabel am Mac trennen (Strom und Daten weg — Gerät schaltet sofort ab)."
      POW_ON="USB-C wieder am selben Mac-Port anschließen."
      SKIP_TESTS="T-A3 T-B2 T-D1 T-D2"
      ;;
    split_power_data)
      HW_LABEL="Getrennte Versorgung (Netzteil + USB-Daten)"
      POW_OFF="HomePod vom Strom trennen (Netzteil/USB-C-Versorgung)."
      POW_ON="HomePod wieder an Strom anschließen."
      SKIP_TESTS=""
      ;;
  esac
}

test_is_skipped() {
  local tid="$1"
  case " $SKIP_TESTS " in
    *" $tid "*) return 0 ;;
    *) return 1 ;;
  esac
}

skip_test() {
  local tid="$1" title="$2" reason="$3"
  local rep="$LOGDIR/${tid}_report.txt"
  SKIPPED_COUNT=$((SKIPPED_COUNT + 1))
  echo ""
  echo "===================================="
  echo "TEST $tid — SKIPPED (Hardware not supported)"
  echo "Profil: $HW_LABEL"
  echo "Grund: $reason"
  echo "===================================="
  {
    echo "======== TEST_REPORT $tid ========"
    echo "title=$title"
    echo "status=SKIPPED"
    echo "skip_reason=Hardware not supported"
    echo "hardware_mode=$HARDWARE_MODE"
    echo "hardware_label=$HW_LABEL"
    echo "detail=$reason"
    echo "time_end=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo ""
    echo "--- Bewertung ---"
    echo "Nicht aussagekräftig auf diesem Hardwareaufbau — Test übersprungen."
    echo "======== END_REPORT $tid ========"
  } | tee "$rep"
  echo ""
}

run_test() {
  local tid="$1" title="$2" reason="$3"
  shift 3
  if test_is_skipped "$tid"; then
    skip_test "$tid" "$title" "$reason"
    return 0
  fi
  RAN_COUNT=$((RAN_COUNT + 1))
  "$@"
}

observe_phase() {
  local tid="$1" phase="$2" dur="$3"
  local log="$LOGDIR/${tid}_${phase}.watch.txt"
  local label="${tid}_${phase}"
  echo ""
  echo ">>> Beobachtung: ${dur}s @ ${WATCH_INTERVAL}s Intervall"
  echo ">>> Log: $log"
  bash "$WATCH" "$dur" "$log" "$WATCH_INTERVAL" "$SNAPDIR" "$label" &
  local wp=$!
  local left=$dur
  while kill -0 "$wp" 2>/dev/null && [ "$left" -gt 0 ]; do
    printf "\r    Countdown: %3d s   " "$left"
    sleep 1
    left=$((left - 1))
  done
  wait "$wp" 2>/dev/null || true
  printf "\r    Countdown: fertig.     \n"
  if grep -q '^ALERT' "$log" 2>/dev/null; then
    echo "!!! ALERTS in $label — siehe Log"
    NEW_STATE=1
  fi
}

test_report() {
  local tid="$1" title="$2"
  local rep="$LOGDIR/${tid}_report.txt"
  local files
  files=$(ls "$LOGDIR/${tid}"_*.watch.txt 2>/dev/null || true)
  {
    echo "======== TEST_REPORT $tid ========"
    echo "title=$title"
    echo "status=RUN"
    echo "hardware_mode=$HARDWARE_MODE"
    echo "time_end=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo ""
    echo "--- Änderungen (CHANGE) ---"
    if [ -n "$files" ]; then
      grep -h '^CHANGE' $files 2>/dev/null || echo "(keine)"
    else
      echo "(keine Watch-Logs)"
    fi
    echo ""
    echo "--- Alerts ---"
    if [ -n "$files" ]; then
      grep -h '^ALERT' $files 2>/dev/null || echo "(keine)"
    else
      echo "(keine)"
    fi
    echo ""
    echo "--- Endzustand ---"
    if [ -n "$files" ]; then
      grep -h '^STATE\|^CHANGE' $files 2>/dev/null | tail -1
    fi
    echo ""
    echo "--- Bewertung ---"
    if grep -q 'ALERT PID_CHANGE\|ALERT IRECOVERY_OK\|ALERT DEVICE_APPEAR' $files 2>/dev/null; then
      echo "Auffällig: relevanter Zustandswechsel — Snapshots in $SNAPDIR"
    elif grep -q '^CHANGE' $files 2>/dev/null; then
      echo "Kleinere USB/Lockdown-Änderungen ohne PID-Wechsel"
    else
      echo "Kein messbarer Zustandswechsel in Beobachtungsfenstern"
    fi
    echo "======== END_REPORT $tid ========"
  } | tee "$rep"
  echo ""
}

write_hardware_matrix() {
  local f="$LOGDIR/hardware_test_matrix.txt"
  {
    echo "======== HARDWARE_TEST_MATRIX ========"
    echo "hardware_mode=$HARDWARE_MODE"
    echo "hardware_label=$HW_LABEL"
    echo "detected_at=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo ""
    if [ "$HARDWARE_MODE" = "single_usb_c" ]; then
      echo "Profil: Single USB-C (Power + Data)"
      echo "Annahme: Mac USB-C liefert Strom und Daten gleichzeitig."
      echo "USB-Trennung = sofortiger Stromverlust."
      echo ""
      echo "| Test | Status | Beschreibung |"
      echo "|------|--------|--------------|"
      echo "| T00 | RUN | Baseline Normal-USB |"
      echo "| T-A1 | RUN | USB-C Power Cycle 10 s |"
      echo "| T-A2 | RUN | USB-C Power Cycle 15 s |"
      echo "| T-A3 | SKIP | Datenpfad trennen — erfordert getrennte Versorgung |"
      echo "| T-B1 | RUN | Verbunden beobachten (kein Restore-Klick) |"
      echo "| T-B2 | SKIP | USB beim Boot — erfordert Strom ohne USB |"
      echo "| T-C1 | RUN | Factory Reset (USB trennen/anstecken + Touch) |"
      echo "| T-C2 | RUN | Touch-Hold Reset (USB verbunden) |"
      echo "| T-D1 | SKIP | Touch + USB anschließen — erfordert Strom ohne USB |"
      echo "| T-D2 | SKIP | USB während Reset trennen — erfordert Datenpfad ohne Stromverlust |"
      echo "| T-S1 | RUN | Cold-Boot USB-Enumeration nach Reconnect |"
      echo "| T-E1 | RUN | Post-Test Beobachtung |"
      echo ""
      echo "Nicht aussagekräftig (SKIP): T-A3, T-B2, T-D1, T-D2"
      echo "Fokus: USB enumerate/vanish, PID-Wechsel, NCM, irecovery, Touch-Reset unter durchgängiger oder zyklischer USB-Versorgung."
    else
      echo "Profil: Getrennte Versorgung (Netzteil + USB-Daten)"
      echo ""
      echo "| Test | Status | Beschreibung |"
      echo "|------|--------|--------------|"
      echo "| T00 | RUN | Baseline |"
      echo "| T-A1 | RUN | Power Cycle 10 s |"
      echo "| T-A2 | RUN | Power Cycle 15 s (weiß blinkend beobachtbar) |"
      echo "| T-A3 | RUN | USB-Datenpfad trennen 10 s |"
      echo "| T-B1 | RUN | Restore-Pfad beobachten |"
      echo "| T-B2 | RUN | USB-C beim Boot innerhalb 5 s |"
      echo "| T-C1 | RUN | Factory Reset |"
      echo "| T-C2 | RUN | Touch-Hold Reset |"
      echo "| T-D1 | RUN | Touch + USB-C |"
      echo "| T-D2 | RUN | USB während Reset trennen |"
      echo "| T-S1 | SKIP | Nur für Single-USB-C Profil |"
      echo "| T-E1 | RUN | Post-Test Beobachtung |"
    fi
    echo "======== END_MATRIX ========"
  } | tee "$f"
}

# --- Test implementations ---

run_T00() {
  draw_box "T00 — Baseline" \
    "Keine Aktion am Gerät." \
    "USB-C verbunden lassen." \
    "Normalzustand messen (30 s)."
  wait_enter
  observe_phase "T00" "baseline" 30
  test_report "T00" "Baseline Normal USB"
}

run_T_A1() {
  if [ "$HARDWARE_MODE" = "single_usb_c" ]; then
    draw_box "T-A1 — USB-C Power Cycle 10 s (Apple 108389)" \
      "$POW_OFF" \
      "Mindestens 10 Sekunden warten."
  else
    draw_box "T-A1 — Power Cycle 10 s (Apple 108389)" \
      "$POW_OFF" \
      "Mindestens 10 Sekunden warten."
  fi
  wait_enter
  observe_phase "T-A1" "unplugged" 15
  draw_box "T-A1 — Schritt 2" \
    "$POW_ON" \
    "NICHT auf Wiederherstellen in Finder klicken."
  wait_enter
  observe_phase "T-A1" "replugged" 30
  test_report "T-A1" "Power cycle 10s"
}

run_T_A2() {
  if [ "$HARDWARE_MODE" = "single_usb_c" ]; then
    draw_box "T-A2 — USB-C Power Cycle 15 s (Apple 101607)" \
      "$POW_OFF" \
      "15 Sekunden warten."
  else
    draw_box "T-A2 — Power Cycle 15 s (Apple 101607)" \
      "$POW_OFF" \
      "15 Sekunden warten (weiß blinkende LED beobachten falls sichtbar)."
  fi
  wait_enter
  observe_phase "T-A2" "unplugged" 20
  draw_box "T-A2 — Schritt 2" "$POW_ON"
  wait_enter
  observe_phase "T-A2" "replugged" 30
  test_report "T-A2" "Power cycle 15s"
}

run_T_A3() {
  draw_box "T-A3 — USB-C Datenpfad trennen" \
    "USB-C Kabel am Mac trennen (Gerät bleibt am Netzteil)." \
    "10 Sekunden warten."
  wait_enter
  observe_phase "T-A3" "usb_unplug" 15
  draw_box "T-A3 — Schritt 2" "USB-C wieder an denselben Mac-Port."
  wait_enter
  observe_phase "T-A3" "usb_replug" 30
  test_report "T-A3" "USB-C disconnect 10s (data only)"
}

run_T_B1() {
  if [ "$HARDWARE_MODE" = "single_usb_c" ]; then
    draw_box "T-B1 — Verbunden beobachten (ohne Restore-Klick)" \
      "USB-C mit Mac verbunden lassen." \
      "Finder darf Gerät zeigen — NICHT auf Wiederherstellen klicken." \
      "Hinweis: LED-Zustände ohne separates Netzteil hier nur eingeschränkt interpretierbar."
  else
    draw_box "T-B1 — Restore-Beobachtung (ohne Restore-Klick)" \
      "USB-C mit Mac verbunden lassen." \
      "Orange blinkende LED notieren falls sichtbar." \
      "Finder darf Gerät zeigen — NICHT auf Wiederherstellen klicken."
  fi
  wait_enter
  observe_phase "T-B1" "restore_observe" 45
  test_report "T-B1" "Restore path observe"
}

run_T_B2() {
  draw_box "T-B2 — USB-C beim Boot" \
    "HomePod vom Strom trennen."
  wait_enter
  draw_box "T-B2 — Schritt 2" \
    "Wieder anstecken — bei weißem Spin USB-C an Mac innerhalb 5 s."
  wait_enter
  observe_phase "T-B2" "boot_usb" 45
  test_report "T-B2" "USB-C at boot"
}

run_T_C1() {
  draw_box "T-C1 — Manueller Factory Reset (Apple 108389)" \
    "$POW_OFF"
  wait_enter
  observe_phase "T-C1" "unplug" 12
  draw_box "T-C1 — Schritt 2" \
    "$POW_ON" \
    "10 Sekunden warten."
  wait_enter
  observe_phase "T-C1" "replug_wait" 15
  draw_box "T-C1 — Schritt 3" \
    "Finger auf Oberseite halten." \
    "Weißer Spinner wird rot." \
    "Durch 3 Pieptöne halten, dann loslassen."
  wait_enter
  observe_phase "T-C1" "touch_reset" 60
  test_report "T-C1" "Manual factory reset"
}

run_T_C2() {
  draw_box "T-C2 — Touch-Hold Reset" \
    "USB-C verbunden lassen — Gerät eingeschaltet." \
    "Finger auf Oberseite halten bis rot + 3 Pieptöne."
  wait_enter
  observe_phase "T-C2" "touch_hold" 60
  test_report "T-C2" "Touch-hold only"
}

run_T_D1() {
  draw_box "T-D1 — Touch + USB-C (schwach belegt)" \
    "Finger auf Oberseite legen und halten." \
    "USB-C an Mac anschließen." \
    "15 Sekunden weiterhalten."
  wait_enter
  observe_phase "T-D1" "touch_usb" 30
  test_report "T-D1" "Touch + USB-C"
}

run_T_D2() {
  draw_box "T-D2 — USB-C während Reset (schwach belegt)" \
    "Manuellen Reset starten bis roter Spinner." \
    "Dann USB-C am Mac trennen (Datenpfad)." \
    "10 Sekunden warten."
  wait_enter
  observe_phase "T-D2" "mid_reset_unplug" 15
  draw_box "T-D2 — Schritt 2" "USB-C wieder verbinden."
  wait_enter
  observe_phase "T-D2" "reconnect" 30
  test_report "T-D2" "USB detach during reset"
}

run_T_S1() {
  draw_box "T-S1 — Cold-Boot USB-Enumeration" \
    "$POW_OFF" \
    "5 Sekunden warten."
  wait_enter
  observe_phase "T-S1" "off" 8
  draw_box "T-S1 — Schritt 2" \
    "$POW_ON" \
    "USB-Enumeration vom Mac aus beobachten (45 s)."
  wait_enter
  observe_phase "T-S1" "cold_boot" 45
  test_report "T-S1" "Cold-boot USB enumeration"
}

run_T_E1() {
  draw_box "T-E1 — Post-Test Beobachtung" \
    "Keine weitere Aktion." \
    "30 s Normalzustand nach vorherigen Tests."
  wait_enter
  observe_phase "T-E1" "post" 30
  test_report "T-E1" "Post-test observe"
}

# --- Legacy automated path ---

run_automated_legacy() {
  echo "MODE=AUTOMATED legacy fast path hardware=$HARDWARE_MODE"
  run_watch_legacy() {
    local t="$1" d="${2:-30}"
    if test_is_skipped "$t"; then
      skip_test "$t" "$t" "Hardware not supported on $HW_LABEL"
      return 0
    fi
    RAN_COUNT=$((RAN_COUNT + 1))
    bash "$WATCH" "$d" "$LOGDIR/${t}.watch.txt" "$WATCH_INTERVAL" "$SNAPDIR" "$t"
    test_report "$t" "$t automated"
  }
  run_watch_legacy "T00" 30
  run_watch_legacy "T-A1" 30
  run_watch_legacy "T-A2" 30
  run_watch_legacy "T-A3" 30
  run_watch_legacy "T-B1" 45
  run_watch_legacy "T-B2" 45
  run_watch_legacy "T-C1" 60
  run_watch_legacy "T-C2" 60
  run_watch_legacy "T-D1" 30
  run_watch_legacy "T-D2" 30
  if [ "$HARDWARE_MODE" = "single_usb_c" ]; then
    run_watch_legacy "T-S1" 45
  fi
  run_watch_legacy "T-E1" 30
}

# --- Main ---

detect_hardware_mode
apply_hardware_profile
write_hardware_matrix

echo "SWEEP_START stamp=$STAMP mode=${AUTOMATED:-interactive} hardware=$HARDWARE_MODE"
echo "HARDWARE_LABEL=$HW_LABEL"
echo "LOGDIR=$LOGDIR"
echo "BASELINE_PID=$BASELINE_PID"
echo "Constraints: no Restore click, no firmware, no exploit"
{
  echo "hardware_mode=$HARDWARE_MODE"
  echo "hardware_label=$HW_LABEL"
  echo "skip_tests=$SKIP_TESTS"
} >"$LOGDIR/hardware_mode.txt"

if [ "${AUTOMATED:-0}" = "1" ]; then
  run_automated_legacy
else
  echo ""
  echo "INTERACTIVE HULK MODE — Operator am Terminal (/dev/tty) erforderlich."
  echo "Hardware: $HW_LABEL"
  if [ -n "$SKIP_TESTS" ]; then
    echo "Übersprungen auf diesem Aufbau: $SKIP_TESTS"
  fi
  echo "Strg+C zum Abbrechen."
  echo ""
  run_test "T00" "Baseline" "" run_T00
  run_test "T-A1" "Power cycle 10s" "" run_T_A1
  run_test "T-A2" "Power cycle 15s" "" run_T_A2
  run_test "T-A3" "USB data disconnect" \
    "Erfordert getrennte Strom-/Datenpfade — auf Single USB-C ist USB-Trennung = Stromverlust." run_T_A3
  run_test "T-B1" "Connected observe" "" run_T_B1
  run_test "T-B2" "USB at boot" \
    "Erfordert Stromversorgung ohne USB — beim Single-USB-C-Aufbau nicht möglich." run_T_B2
  run_test "T-C1" "Factory reset" "" run_T_C1
  run_test "T-C2" "Touch-hold reset" "" run_T_C2
  run_test "T-D1" "Touch + USB connect" \
    "Erfordert eingeschaltetes Gerät ohne USB — dann USB anschließen." run_T_D1
  run_test "T-D2" "USB detach during reset" \
    "Erfordert Datenpfad-Trennung bei laufender Stromversorgung." run_T_D2
  if [ "$HARDWARE_MODE" = "single_usb_c" ]; then
    run_test "T-S1" "Cold-boot enumeration" "" run_T_S1
  else
    skip_test "T-S1" "Cold-boot enumeration" "Nur für Single-USB-C Profil relevant."
  fi
  run_test "T-E1" "Post-test observe" "" run_T_E1
fi

echo ""
echo "SWEEP_END new_state_detected=$NEW_STATE ran=$RAN_COUNT skipped=$SKIPPED_COUNT"
echo "Snapshots: $SNAPDIR"

SUMMARY="$LOGDIR/sweep_summary.txt"
{
  echo "======== SWEEP_SUMMARY ========"
  echo "stamp=$STAMP mode=${AUTOMATED:-interactive}"
  echo "hardware_mode=$HARDWARE_MODE"
  echo "hardware_label=$HW_LABEL"
  echo "new_state_detected=$NEW_STATE"
  echo "tests_ran=$RAN_COUNT tests_skipped=$SKIPPED_COUNT"
  echo "logdir=$LOGDIR"
  echo ""
  echo "--- Hardware-Profil ---"
  cat "$LOGDIR/hardware_test_matrix.txt"
  echo ""
  echo "--- Übersprungene Tests (nicht aussagekräftig) ---"
  for f in "$LOGDIR"/*_report.txt; do
    [ -f "$f" ] || continue
    grep -q 'status=SKIPPED' "$f" || continue
    tid=$(basename "$f" _report.txt)
    detail=$(grep '^detail=' "$f" | head -1 | cut -d= -f2-)
    echo "$tid: $detail"
  done
  echo ""
  echo "--- Testberichte (ausgeführt) ---"
  for f in "$LOGDIR"/*_report.txt; do
    [ -f "$f" ] || continue
    grep -q 'status=SKIPPED' "$f" && continue
    echo "# $(basename "$f")"
    sed -n '/--- Bewertung ---/,/END_REPORT/p' "$f" | head -5
    echo ""
  done
  echo "--- Alerts gesamt ---"
  grep -h '^ALERT' "$LOGDIR"/*.watch.txt 2>/dev/null || echo "(keine)"
  echo ""
  echo "--- Snapshots ---"
  ls -1 "$SNAPDIR" 2>/dev/null || echo "(keine)"
  echo "======== END_SUMMARY ========"
} | tee "$SUMMARY"

REDACT="$EXPORTDIR/live_usb_states_redacted.txt"
: >"$REDACT"
for f in "$LOGDIR"/*.watch.txt; do
  [ -f "$f" ] || continue
  echo "# $(basename "$f")" >>"$REDACT"
  sed -E 's/ECID:[0-9A-Fa-f]+/ECID:[REDACTED]/g;s/[0-9A-Fa-f]{16}/[REDACTED]/g' "$f" >>"$REDACT"
  echo "" >>"$REDACT"
done
cp "$LOGDIR/sweep.stdout.txt" "$EXPORTDIR/sweep_chronology_redacted.txt" 2>/dev/null || true
cp "$LOGDIR/hardware_mode.txt" "$EXPORTDIR/" 2>/dev/null || true
cp "$LOGDIR/hardware_test_matrix.txt" "$EXPORTDIR/" 2>/dev/null || true
for f in "$LOGDIR"/*_report.txt; do
  [ -f "$f" ] && cp "$f" "$EXPORTDIR/" 2>/dev/null || true
done
cp "$SUMMARY" "$EXPORTDIR/sweep_summary.txt" 2>/dev/null || true

exit 0
