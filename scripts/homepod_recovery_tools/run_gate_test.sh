#!/usr/bin/env bash
# run_gate_test.sh — HomePod Research Gate Runner (G0–G4)
# Usage:
#   ./tools/run_gate_test.sh G0
#   ./tools/run_gate_test.sh G0 --note "Apple 20W Power-only"
#   ./tools/run_gate_test.sh G1 --dry-run
# Safety: does not auto-start other gates; G2/G3 require exact accept strings.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:${PATH:-}"
export PATH

GATE=""
NOTE=""
DRY_RUN=0
UDID_DEFAULT="<REDACTED_DEVICE_ID>"

usage() {
  cat <<'EOF'
Usage: run_gate_test.sh GATE [--note TEXT] [--dry-run] [--udid UDID]

GATE: G0 | G1 | G2 | G3 | G4

  G0  Power-only (Netzteil, Heimnetz)
  G1  Mac-USB Baseline
  G2  EnterRecovery (requires: I ACCEPT G2)
  G3  Finder Update/Restore assist (requires: I ACCEPT RESTORE RISK)
  G4  Firmware comparison (local IPSWs required)

--dry-run   Structure + mock captures only; no EnterRecovery / no Restore prompts executed as live actions
EOF
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    G0|G1|G2|G3|G4) GATE="$1"; shift ;;
    --note) NOTE="${2:-}"; shift 2 ;;
    --dry-run) DRY_RUN=1; shift ;;
    --udid) UDID_DEFAULT="${2:-}"; shift 2 ;;
    -h|--help) usage; exit 0 ;;
    *) echo "Unknown arg: $1" >&2; usage; exit 2 ;;
  esac
done

if [[ -z "$GATE" ]]; then
  usage
  exit 2
fi

# --- paths ---
TS="$(date +%Y%m%d_%H%M%S)"
RUN_ID="${TS}_${GATE}"
RUN_DIR="$ROOT/evidence/runs/${RUN_ID}"
if [[ -e "$RUN_DIR" ]]; then
  echo "ERROR: evidence dir already exists (refuse overwrite): $RUN_DIR" >&2
  exit 1
fi

mkdir -p "$RUN_DIR"/{before,during,after,diff}
CMDS_LOG="$RUN_DIR/commands.log"
META="$RUN_DIR/metadata.txt"
OBS_FILE="$RUN_DIR/operator_observations.txt"
START_EPOCH="$(date +%s)"
START_ISO="$(date -u +%Y-%m-%dT%H:%M:%SZ)"

SNAPSHOT="$ROOT/tools/capture_state_snapshot.sh"
LOCKDOWN_SWEEP=""
for cand in \
  "$ROOT/tools/lockdown_domain_sweep" \
  "/Users/<USER>/Desktop/LunaPod_Export/tools/lockdown_domain_sweep"
do
  if [[ -x "$cand" ]]; then LOCKDOWN_SWEEP="$cand"; break; fi
done

ENTER_BIN=""
for cand in \
  "$ROOT/tools/enter_recovery_once" \
  "$ROOT/bin/enter_recovery_once" \
  "/Users/<USER>/Desktop/LunaPod_Export/tools/enter_recovery_once"
do
  if [[ -x "$cand" ]]; then ENTER_BIN="$cand"; break; fi
done

EXIT_BIN=""
for cand in \
  "$ROOT/tools/exit_recovery_once" \
  "/Users/<USER>/Desktop/LunaPod_Export/tools/exit_recovery_once"
do
  if [[ -x "$cand" ]]; then EXIT_BIN="$cand"; break; fi
done

FIRMWARE_DIR="${HOMEPOD_FIRMWARE_DIR:-$ROOT/firmware}"

# --- helpers ---
log() {
  printf '[%s] %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$*" | tee -a "$CMDS_LOG"
}

die() {
  log "FATAL: $*"
  echo "FATAL: $*" >&2
  exit 1
}

require_tool() {
  local t="$1"
  if ! command -v "$t" >/dev/null 2>&1; then
    die "missing tool: $t"
  fi
}

# Run a command; log start/end/exit; save stdout/stderr under a label dir
# Usage: run_logged LABEL -- command args...
run_logged() {
  local label="$1"; shift
  if [[ "${1:-}" == "--" ]]; then shift; fi
  local outdir="$RUN_DIR/cmd_${label}"
  mkdir -p "$outdir"
  local start_ts end_ts rc
  start_ts="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  log "CMD_START label=$label cmd=$*"
  set +e
  "$@" >"$outdir/stdout.txt" 2>"$outdir/stderr.txt"
  rc=$?
  set -e
  end_ts="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  {
    echo "label=$label"
    echo "start=$start_ts"
    echo "end=$end_ts"
    echo "exit=$rc"
    echo "cmd=$*"
  } >"$outdir/meta.txt"
  log "CMD_END label=$label exit=$rc"
  echo "$rc" >"$outdir/exit_code.txt"
  return 0
}

pause_enter() {
  local msg="$1"
  echo
  echo "========================================"
  echo "$msg"
  echo "========================================"
  if [[ "$DRY_RUN" -eq 1 ]]; then
    log "DRY_RUN: skip wait for Enter"
    echo "(dry-run: Enter übersprungen)"
    return 0
  fi
  read -r -p "Drücke Enter zum Fortfahren… " _
}

ask_led() {
  local which="$1" # before|after
  local ans=""
  if [[ "$DRY_RUN" -eq 1 ]]; then
    echo "LED_${which}=dry-run-mock" >>"$OBS_FILE"
    echo "dry-run" >"$RUN_DIR/led_${which}.txt"
    return 0
  fi
  cat <<EOF
LED-Zustand ($which):
1 = weiß
2 = orange blinkend
3 = orange dauerhaft
4 = kein Licht
5 = anderer Zustand
EOF
  read -r -p "Auswahl [1-5]: " ans
  case "$ans" in
    1) echo "weiß" >"$RUN_DIR/led_${which}.txt" ;;
    2) echo "orange blinkend" >"$RUN_DIR/led_${which}.txt" ;;
    3) echo "orange dauerhaft" >"$RUN_DIR/led_${which}.txt" ;;
    4) echo "kein Licht" >"$RUN_DIR/led_${which}.txt" ;;
    5)
      read -r -p "Beschreibe LED: " descr
      echo "anderer: ${descr}" >"$RUN_DIR/led_${which}.txt"
      ;;
    *) echo "unbekannt:${ans}" >"$RUN_DIR/led_${which}.txt" ;;
  esac
  echo "LED_${which}=$(cat "$RUN_DIR/led_${which}.txt")" >>"$OBS_FILE"
}

ask_yn_unknown() {
  local prompt="$1" key="$2"
  local ans=""
  if [[ "$DRY_RUN" -eq 1 ]]; then
    echo "${key}=unbekannt (dry-run)" >>"$OBS_FILE"
    echo "unbekannt" >"$RUN_DIR/${key}.txt"
    return 0
  fi
  read -r -p "${prompt} [j/n/unbekannt]: " ans
  case "$ans" in
    j|J|y|Y|ja|Ja) echo "j" >"$RUN_DIR/${key}.txt" ;;
    n|N|nein|Nein) echo "n" >"$RUN_DIR/${key}.txt" ;;
    *) echo "unbekannt" >"$RUN_DIR/${key}.txt" ;;
  esac
  echo "${key}=$(cat "$RUN_DIR/${key}.txt")" >>"$OBS_FILE"
}

capture_snapshot() {
  local dest="$1" note="$2"
  mkdir -p "$dest"
  if [[ "$DRY_RUN" -eq 1 ]]; then
    mkdir -p "$dest"
    echo "DRY_RUN mock snapshot note=$note" >"$dest/meta.txt"
    echo "CAPTURE_OK dry-run" >"$dest/CAPTURE_OK.txt"
    echo "mock HomePod idProduct=4784 UsbPowerSinkAllocation=500" >"$dest/usb_ioreg_hits.txt"
    echo "MOCK <DEVICE_NAME> airplay" >"$dest/mdns_airplay.txt"
    log "DRY_RUN snapshot -> $dest"
    return 0
  fi
  [[ -x "$SNAPSHOT" ]] || die "missing $SNAPSHOT"
  # snapshot itself may return non-zero if dns-sd killed; tolerate
  set +e
  bash "$SNAPSHOT" "$dest" "$note"
  local rc=$?
  set -e
  log "snapshot dest=$dest rc=$rc"
}

extract_usb_pid() {
  local dir="$1"
  local out="$dir/EXTRACTED_usb_pid.txt"
  local p=""
  if [[ -f "$dir/usb_ioreg_homepod.txt" ]]; then
    p="$(rg -m1 '"idProduct" = ([0-9]+)' -or '$1' "$dir/usb_ioreg_homepod.txt" 2>/dev/null || true)"
  fi
  if [[ -z "$p" && -f "$dir/usb_ioreg_hits.txt" ]]; then
    p="$(rg -m1 '"idProduct" = ([0-9]+)' -or '$1' "$dir/usb_ioreg_hits.txt" 2>/dev/null || true)"
  fi
  if [[ -f "$dir/usb_sp.txt" ]] && rg -qi 'Product ID: 0x12b0' "$dir/usb_sp.txt"; then
    echo "0x12B0" >"$out"; return 0
  fi
  if [[ -f "$dir/usb_sp.txt" ]] && rg -qi 'Product ID: 0x1281' "$dir/usb_sp.txt"; then
    echo "0x1281" >"$out"; return 0
  fi
  case "$p" in
    4784) echo "0x12B0" >"$out" ;;
    4737) echo "0x1281" >"$out" ;;
    "") echo "none" >"$out" ;;
    *) printf 'decimal:%s\n' "$p" >"$out" ;;
  esac
}

extract_sink() {
  local dir="$1"
  rg -m1 'UsbPowerSinkAllocation" = ([0-9]+)' -or '$1' "$dir/usb_ioreg_homepod.txt" 2>/dev/null \
    >"$dir/EXTRACTED_sink_ma.txt" || echo "n/a" >"$dir/EXTRACTED_sink_ma.txt"
}

capture_mdns_extra() {
  local dest="$1"
  mkdir -p "$dest/mdns"
  if [[ "$DRY_RUN" -eq 1 ]]; then
    echo "dry-run mdns" >"$dest/mdns/airplay_B.txt"
    return 0
  fi
  local svc fn
  for pair in "_airplay._tcp:airplay_B" "_raop._tcp:raop_B" "_hap._tcp:hap_B" "_companion-link._tcp:companion_B"; do
    svc="${pair%%:*}"; fn="${pair##*:}"
    set +e
    ( dns-sd -B "$svc" local. >"$dest/mdns/${fn}.txt" 2>&1 &
      local sp=$!
      sleep 5
      kill "$sp" 2>/dev/null
      wait "$sp" 2>/dev/null
    )
    set -e
  done
  set +e
  ( dns-sd -L "<DEVICE_NAME>" _airplay._tcp local. >"$dest/mdns/airplay_L_wz2.txt" 2>&1 &
    local sp=$!; sleep 4; kill "$sp" 2>/dev/null; wait "$sp" 2>/dev/null )
  ( dns-sd -L "<DEVICE_NAME>" _companion-link._tcp local. >"$dest/mdns/companion_L_wz2.txt" 2>&1 &
    local sp=$!; sleep 3; kill "$sp" 2>/dev/null; wait "$sp" 2>/dev/null )
  ( dns-sd -L "HomePodSensor 138543" _hap._tcp local. >"$dest/mdns/hap_L.txt" 2>&1 &
    local sp=$!; sleep 3; kill "$sp" 2>/dev/null; wait "$sp" 2>/dev/null )
  ( dns-sd -G v4 <DEVICE_NAME>-2.local >"$dest/mdns/dns_a_wz2.txt" 2>&1 &
    local sp=$!; sleep 3; kill "$sp" 2>/dev/null; wait "$sp" 2>/dev/null )
  set -e
}

capture_net_host() {
  local dest="$1"
  mkdir -p "$dest/net"
  ifconfig >"$dest/net/ifconfig.txt" 2>&1 || true
  netstat -rn >"$dest/net/routes.txt" 2>&1 || true
  ipconfig getifaddr en0 >"$dest/net/en0_ip.txt" 2>&1 || true
}

capture_lockdown_flags() {
  local dest="$1"
  mkdir -p "$dest/lockdown"
  if [[ "$DRY_RUN" -eq 1 ]]; then
    echo 'HostAttached => true' >"$dest/lockdown/host.txt"
    echo 'ExternalConnected => true' >"$dest/lockdown/battery.txt"
    return 0
  fi
  if [[ -z "$LOCKDOWN_SWEEP" ]]; then
    echo "lockdown_domain_sweep not found" >"$dest/lockdown/MISSING.txt"
    return 0
  fi
  printf '%s\n' 'com.apple.mobile.battery' >"$dest/lockdown/domains.txt"
  set +e
  "$LOCKDOWN_SWEEP" --outdir "$dest/lockdown" --udid "$UDID_DEFAULT" --run-id gate --domains "$dest/lockdown/domains.txt" \
    >"$dest/lockdown/sweep.log" 2>&1
  set -e
  if [[ -f "$dest/lockdown/plist/gate/_global_.pass1.plist" ]]; then
    plutil -p "$dest/lockdown/plist/gate/_global_.pass1.plist" 2>/dev/null \
      | rg 'HostAttached|TrustedHost|ProductType|BuildVersion|Firmware' \
      >"$dest/lockdown/host.txt" || true
  fi
  if [[ -f "$dest/lockdown/plist/gate/com_apple_mobile_battery.pass1.plist" ]]; then
    plutil -p "$dest/lockdown/plist/gate/com_apple_mobile_battery.pass1.plist" 2>/dev/null \
      >"$dest/lockdown/battery.txt" || true
  fi
}

capture_coredevice() {
  local dest="$1"
  mkdir -p "$dest/cd"
  xcrun devicectl list devices >"$dest/cd/devicectl_list.txt" 2>&1 || true
  /usr/libexec/remotectl list >"$dest/cd/remotectl_list.txt" 2>&1 || true
}

capture_procs() {
  local dest="$1"
  mkdir -p "$dest/procs"
  set +e
  /bin/ps aux 2>/dev/null | rg -i 'usbmuxd|remoted|CoreDevice|airplay|homed|sharingd' | rg -v 'rg -i' \
    >"$dest/procs/relevant.txt" 2>/dev/null
  if [[ ! -s "$dest/procs/relevant.txt" ]]; then
    echo "ps_unavailable_or_empty" >"$dest/procs/relevant.txt"
  fi
  set -e
}

full_phase_capture() {
  local phase="$1" note="$2"
  local dest="$RUN_DIR/$phase"
  mkdir -p "$dest"
  log "PHASE_CAPTURE begin phase=$phase"
  capture_snapshot "$dest/snapshot" "$note"
  capture_mdns_extra "$dest"
  capture_net_host "$dest"
  capture_coredevice "$dest"
  capture_procs "$dest"
  # wired lockdown only meaningful for G1 Mac or when USB present
  if [[ "$GATE" == "G1" || "$GATE" == "G2" || "$GATE" == "G3" ]]; then
    capture_lockdown_flags "$dest"
  fi
  # G0 power-only: still try lockdown briefly (likely fail) — skip to avoid noise
  if [[ "$GATE" == "G0" && "$phase" == "before" && "$DRY_RUN" -eq 0 ]]; then
    : # optional skip
  fi
  extract_usb_pid "$dest/snapshot"
  extract_sink "$dest/snapshot"
  # airplay visibility heuristic
  if rg -q 'AudioAccessory5,1|<DEVICE_NAME>\\032\(2\)|<DEVICE_NAME> \(2\)' "$dest/mdns/airplay_L_wz2.txt" 2>/dev/null \
    || rg -q 'model=AudioAccessory5,1' "$dest/mdns/airplay_L_wz2.txt" 2>/dev/null; then
    echo "yes" >"$dest/EXTRACTED_airplay_homepod.txt"
  elif rg -q 'can be reached' "$dest/mdns/airplay_L_wz2.txt" 2>/dev/null; then
    echo "yes" >"$dest/EXTRACTED_airplay_homepod.txt"
  else
    echo "no_or_unknown" >"$dest/EXTRACTED_airplay_homepod.txt"
  fi
  if rg -q '<DEVICE_NAME> \(2\)|@<DEVICE_NAME> \(2\)' "$dest/mdns/raop_B.txt" 2>/dev/null; then
    echo "yes" >"$dest/EXTRACTED_raop_homepod.txt"
  else
    echo "no_or_unknown" >"$dest/EXTRACTED_raop_homepod.txt"
  fi
  log "PHASE_CAPTURE end phase=$phase"
}

make_diff() {
  local a="$RUN_DIR/before" b="$RUN_DIR/after"
  mkdir -p "$RUN_DIR/diff"
  {
    echo "# Automatic file name / presence diff (not semantic causality)"
    echo "generated=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo
    echo "## before EXTRACTS"
    for f in usb_pid sink_ma airplay_homepod raop_homepod; do
      echo -n "before_$f="
      cat "$a/snapshot/EXTRACTED_${f}.txt" 2>/dev/null || cat "$a/EXTRACTED_${f}.txt" 2>/dev/null || echo "n/a"
    done
    # also phase-level extracts
    echo -n "before_airplay="; cat "$a/EXTRACTED_airplay_homepod.txt" 2>/dev/null || echo n/a
    echo -n "before_raop="; cat "$a/EXTRACTED_raop_homepod.txt" 2>/dev/null || echo n/a
    echo -n "before_usb_pid="; cat "$a/snapshot/EXTRACTED_usb_pid.txt" 2>/dev/null || echo n/a
    echo -n "before_sink="; cat "$a/snapshot/EXTRACTED_sink_ma.txt" 2>/dev/null || echo n/a
    echo
    echo "## after EXTRACTS"
    echo -n "after_airplay="; cat "$b/EXTRACTED_airplay_homepod.txt" 2>/dev/null || echo n/a
    echo -n "after_raop="; cat "$b/EXTRACTED_raop_homepod.txt" 2>/dev/null || echo n/a
    echo -n "after_usb_pid="; cat "$b/snapshot/EXTRACTED_usb_pid.txt" 2>/dev/null || echo n/a
    echo -n "after_sink="; cat "$b/snapshot/EXTRACTED_sink_ma.txt" 2>/dev/null || echo n/a
    echo
    echo "## HostAttached / battery (if present)"
    echo "### before host"; cat "$a/lockdown/host.txt" 2>/dev/null || echo n/a
    echo "### after host"; cat "$b/lockdown/host.txt" 2>/dev/null || echo n/a
    echo "### before battery"; cat "$a/lockdown/battery.txt" 2>/dev/null || echo n/a
    echo "### after battery"; cat "$b/lockdown/battery.txt" 2>/dev/null || echo n/a
  } >"$RUN_DIR/diff/summary_diff.txt"

  # list-only diff of file names
  ( cd "$a" && find . -type f | sort ) >"$RUN_DIR/diff/before_files.txt" || true
  ( cd "$b" && find . -type f | sort ) >"$RUN_DIR/diff/after_files.txt" || true
  diff -u "$RUN_DIR/diff/before_files.txt" "$RUN_DIR/diff/after_files.txt" \
    >"$RUN_DIR/diff/files.diff" || true
}

write_checksums() {
  set +e
  (
    cd "$RUN_DIR" || exit 1
    # Prefer -exec to avoid xargs ARG_MAX / sandbox issues
    find . -type f ! -name 'checksums.sha256' ! -name 'checksums.err' -exec shasum -a 256 {} \;
  ) >"$RUN_DIR/checksums.sha256" 2>"$RUN_DIR/checksums.err"
  set -e
  if [[ ! -s "$RUN_DIR/checksums.sha256" ]]; then
    echo "checksum_generation_failed" >>"$RUN_DIR/ERRORS.txt"
    echo "see checksums.err" >"$RUN_DIR/checksums.sha256"
  fi
}

write_metadata() {
  cat >"$META" <<EOF
gate=$GATE
run_id=$RUN_ID
run_dir=$RUN_DIR
start_utc=$START_ISO
note=$NOTE
dry_run=$DRY_RUN
root=$ROOT
udid=$UDID_DEFAULT
hostname=$(scutil --get ComputerName 2>/dev/null || true)
snapshot_tool=$SNAPSHOT
lockdown_sweep=$LOCKDOWN_SWEEP
enter_bin=$ENTER_BIN
exit_bin=$EXIT_BIN
EOF
}

write_readme() {
  local end_iso end_epoch dur
  end_iso="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  end_epoch="$(date +%s)"
  dur=$((end_epoch - START_EPOCH))
  local pid_b pid_a led_b led_a air raop host ext sink err
  pid_b="$(cat "$RUN_DIR/before/snapshot/EXTRACTED_usb_pid.txt" 2>/dev/null || echo n/a)"
  pid_a="$(cat "$RUN_DIR/after/snapshot/EXTRACTED_usb_pid.txt" 2>/dev/null || echo n/a)"
  led_b="$(cat "$RUN_DIR/led_before.txt" 2>/dev/null || echo n/a)"
  led_a="$(cat "$RUN_DIR/led_after.txt" 2>/dev/null || echo n/a)"
  air="$(cat "$RUN_DIR/after/EXTRACTED_airplay_homepod.txt" 2>/dev/null || cat "$RUN_DIR/airplay_sichtbar.txt" 2>/dev/null || echo n/a)"
  raop="$(cat "$RUN_DIR/after/EXTRACTED_raop_homepod.txt" 2>/dev/null || echo n/a)"
  host="$(rg -m1 'HostAttached' "$RUN_DIR/after/lockdown/host.txt" 2>/dev/null || rg -m1 'HostAttached' "$RUN_DIR/before/lockdown/host.txt" 2>/dev/null || echo n/a)"
  ext="$(rg -m1 'ExternalConnected' "$RUN_DIR/after/lockdown/battery.txt" 2>/dev/null || rg -m1 'ExternalConnected' "$RUN_DIR/before/lockdown/battery.txt" 2>/dev/null || echo n/a)"
  sink="$(cat "$RUN_DIR/after/snapshot/EXTRACTED_sink_ma.txt" 2>/dev/null || cat "$RUN_DIR/before/snapshot/EXTRACTED_sink_ma.txt" 2>/dev/null || echo n/a)"
  err="$(cat "$RUN_DIR/ERRORS.txt" 2>/dev/null || echo none)"
  local obs
  obs="$(cat "$OBS_FILE" 2>/dev/null || echo none)"

  cat >"$RUN_DIR/README.md" <<EOF
# Gate-Test
- Gate: $GATE
- Startzeit: $START_ISO
- Endzeit: $end_iso
- Dauer: ${dur}s
- Dry-run: $DRY_RUN
- Note: $NOTE
- HomePod-Zustand vorher: siehe before/
- HomePod-Zustand nachher: siehe after/
- USB-PID vorher: $pid_b
- USB-PID nachher: $pid_a
- LED vorher: $led_b
- LED nachher: $led_a
- AirPlay sichtbar: $air
- RAOP sichtbar: $raop
- HostAttached: $host
- ExternalConnected: $ext
- Sink Allocation: $sink
- Fehler: $err
- Benutzerbeobachtung:
\`\`\`
$obs
\`\`\`

## Ergebnis

Nur Korrelationen / Differenzen — **keine automatische Kausalität**.

BEWIESEN:
- Evidenzordner erzeugt: \`$RUN_DIR\`
- before/after Snapshots vorhanden (oder dry-run mocks)
- Siehe \`diff/summary_diff.txt\` für Extrakte

WAHRSCHEINLICH:
- (manuell vom Operator zu ergänzen nach Review der Diffs)

SPEKULATION:
- (keine automatischen Kausalaussagen)

## Offene Punkte
- Manuelle Review der mdns-/USB-Rohdaten
- LED-/AirPlay-Operatorantworten prüfen

## Nächster sinnvoller Gate-Test
- Nach G0: G1 zur Mac-USB-Reproduktion
- Nach G1: G0 falls noch kein Power-only
- G2/G3 nur mit expliziter Freigabe und Restore-Plan
EOF
}

# -------------- gate implementations --------------

gate_G0() {
  pause_enter "$(cat <<'EOF'
G0 POWER-ONLY
1. HomePod vom Mac trennen.
2. HomePod mit dem originalen Apple-20W-Netzteil verbinden.
3. Warten, bis der Bootvorgang abgeschlossen ist.
4. Mac und HomePod müssen sich im selben Netzwerk befinden.
5. Drücke Enter, sobald der HomePod stabil läuft.
EOF
)"
  ask_led before
  full_phase_capture before "G0 before (often empty USB — ok)"
  # For G0, the meaningful state is "during/after power-only"
  full_phase_capture during "G0 power-only network"
  ask_yn_unknown "War der HomePod in AirPlay sichtbar?" airplay_sichtbar
  ask_yn_unknown "Hat er normal reagiert?" normal_reaktion
  if [[ "$DRY_RUN" -eq 0 ]]; then
    read -r -p "Zusätzliche Beobachtung: " extra || true
    echo "extra=${extra:-}" >>"$OBS_FILE"
  else
    echo "extra=dry-run" >>"$OBS_FILE"
  fi
  ask_led after
  # after = copy during as final power-only state + optional second pass
  full_phase_capture after "G0 after power-only"
}

gate_G1() {
  pause_enter "$(cat <<'EOF'
G1 – Mac-USB-Baseline
1. HomePod direkt mit dem Mac verbinden.
2. Keine weiteren USB-C-Netzteile oder Splitter verwenden.
3. Drücke Enter, sobald die orange LED stabil blinkt.
EOF
)"
  ask_led before
  full_phase_capture before "G1 before (should be Mac-USB)"
  # G1 is baseline — during mirrors before unless user toggles
  ask_yn_unknown "War der HomePod in AirPlay sichtbar?" airplay_sichtbar
  ask_yn_unknown "Hat er normal reagiert?" normal_reaktion
  if [[ "$DRY_RUN" -eq 0 ]]; then
    read -r -p "Zusätzliche Beobachtung: " extra || true
    echo "extra=${extra:-}" >>"$OBS_FILE"
  else
    echo "extra=dry-run" >>"$OBS_FILE"
  fi
  ask_led after
  full_phase_capture after "G1 after Mac-USB baseline"
}

gate_G2() {
  if [[ "$DRY_RUN" -eq 1 ]]; then
    log "DRY_RUN G2: will not invoke EnterRecovery"
    echo "DRY_RUN accept simulated" >"$RUN_DIR/g2_accept.txt"
  else
    echo "WARNUNG:"
    echo "EnterRecovery kann dazu führen, dass der HomePod nicht per Soft-Exit zurückkehrt."
    echo "Ein Finder-Update oder Restore kann notwendig werden."
    echo "Fortfahren? Tippe exakt:"
    echo "I ACCEPT G2"
    local acc=""
    read -r acc
    echo "$acc" >"$RUN_DIR/g2_accept.txt"
    if [[ "$acc" != "I ACCEPT G2" ]]; then
      echo "aborted" >"$RUN_DIR/ERRORS.txt"
      die "G2 aborted (accept string mismatch)"
    fi
  fi

  ask_led before
  full_phase_capture before "G2 before EnterRecovery"
  # Pflicht: Service-Probe (RTSP/Browse/Resolve/Companion/HAP/CoreDevice/NCM) nach jedem Wechsel
  local SVC_PROBE="$ROOT/tools/service_state_probe.sh"
  export MASTER_CSV="$RUN_DIR/service_timeline.csv"
  if [[ -x "$SVC_PROBE" ]]; then
    bash "$SVC_PROBE" "$RUN_DIR/before/service_probe" "01_before" || true
  fi

  mkdir -p "$RUN_DIR/during"
  if [[ "$DRY_RUN" -eq 1 ]]; then
    mkdir -p "$RUN_DIR/during/snapshot"
    echo "dry-run: pretend EnterRecovery" >"$RUN_DIR/during/enter_recovery.log"
    echo "0x1281" >"$RUN_DIR/during/snapshot/EXTRACTED_usb_pid.txt"
    [[ -x "$SVC_PROBE" ]] && bash "$SVC_PROBE" "$RUN_DIR/during/service_probe" "02_during_dry" || true
  else
    [[ -n "$ENTER_BIN" ]] || die "enter_recovery_once binary not found (build from source/enter_recovery_once.c)"
    set +e
    "$ENTER_BIN" send-once "$UDID_DEFAULT" >"$RUN_DIR/during/enter_recovery_stdout.txt" 2>"$RUN_DIR/during/enter_recovery_stderr.txt"
    echo $? >"$RUN_DIR/during/enter_recovery_exit.txt"
    set -e
    # watch PID briefly; probe on first change + when Recovery seen
    local i prev_pid cur_pid seen_rec=0
    prev_pid="$(ioreg -r -n HomePod -l -w0 2>/dev/null | rg -m1 '"idProduct" = ([0-9]+)' -or '$1' || echo none)"
    for i in 1 2 3 4 5 6 7 8 9 10; do
      sleep 2
      cur_pid="$(ioreg -r -n HomePod -l -w0 2>/dev/null | rg -m1 '"idProduct" = ([0-9]+)' -or '$1' || echo none)"
      echo "$cur_pid" >"$RUN_DIR/during/idproduct_poll_${i}.txt"
      if [[ "$cur_pid" != "$prev_pid" && -x "$SVC_PROBE" ]]; then
        bash "$SVC_PROBE" "$RUN_DIR/during/probe_change_${i}" "usb_change_${prev_pid}_to_${cur_pid}" || true
        prev_pid="$cur_pid"
      fi
      if [[ "$cur_pid" == "4737" && "$seen_rec" -eq 0 && -x "$SVC_PROBE" ]]; then
        seen_rec=1
        bash "$SVC_PROBE" "$RUN_DIR/during/probe_recovery_first" "recovery_first_seen" || true
      fi
    done
    full_phase_capture during "G2 during Recovery expected"
    [[ -x "$SVC_PROBE" ]] && bash "$SVC_PROBE" "$RUN_DIR/during/service_probe" "03_during_settle" || true
    # Soft-exit at most once
    if [[ -n "$EXIT_BIN" ]]; then
      log "Attempting soft exit once via $EXIT_BIN"
      set +e
      "$EXIT_BIN" send-once "$UDID_DEFAULT" >"$RUN_DIR/during/exit_recovery_stdout.txt" 2>"$RUN_DIR/during/exit_recovery_stderr.txt"
      echo $? >"$RUN_DIR/during/exit_recovery_exit.txt"
      set -e
      [[ -x "$SVC_PROBE" ]] && bash "$SVC_PROBE" "$RUN_DIR/during/probe_after_soft_exit" "04_after_soft_exit" || true
    else
      echo "exit_recovery_once not found — skip soft exit" >"$RUN_DIR/during/exit_skipped.txt"
    fi
  fi

  pause_enter "Nach Recovery-Versuch: Wenn nötig Finder öffnen. Drücke Enter für after-Snapshot."
  ask_led after
  full_phase_capture after "G2 after"
  [[ -x "$SVC_PROBE" ]] && bash "$SVC_PROBE" "$RUN_DIR/after/service_probe" "05_after" || true
  if [[ "$(cat "$RUN_DIR/after/snapshot/EXTRACTED_usb_pid.txt" 2>/dev/null || echo)" == "0x1281" ]] \
    || [[ "$(cat "$RUN_DIR/during/snapshot/EXTRACTED_usb_pid.txt" 2>/dev/null || echo)" == "0x1281" ]]; then
    echo "Recovery PID observed or expected — Soft-Exit may have failed; Finder Update/Restore may be required (G3)." \
      | tee -a "$RUN_DIR/ERRORS.txt"
  fi
}

gate_G3() {
  if [[ "$DRY_RUN" -eq 1 ]]; then
    echo "DRY_RUN I ACCEPT RESTORE RISK" >"$RUN_DIR/g3_accept.txt"
  else
    echo "G3 startet KEINEN automatischen Restore."
    echo "Tippe exakt: I ACCEPT RESTORE RISK"
    local acc=""
    read -r acc
    echo "$acc" >"$RUN_DIR/g3_accept.txt"
    if [[ "$acc" != "I ACCEPT RESTORE RISK" ]]; then
      echo "aborted" >"$RUN_DIR/ERRORS.txt"
      die "G3 aborted"
    fi
  fi

  ask_led before
  full_phase_capture before "G3 baseline before Finder restore/update"

  mkdir -p "$RUN_DIR/during/firmware_info"
  {
    echo "df_h:"
    df -h /
    echo
    echo "firmware_dir=$FIRMWARE_DIR"
    ls -la "$FIRMWARE_DIR" 2>&1 || echo "(no firmware dir)"
  } >"$RUN_DIR/during/firmware_info/inventory.txt"

  if [[ "$DRY_RUN" -eq 0 ]]; then
    open -a Finder 2>/dev/null || true
    pause_enter "$(cat <<'EOF'
G3 – Finder Update/Restore (MANUELL)
1. Im Finder den HomePod auswählen.
2. Update oder Wiederherstellen NUR mit offizieller Apple-Firmware.
3. HomeKit-/Pairing-Verlust ist möglich.
4. Drücke Enter, WENN der Vorgang abgeschlossen ist (oder abgebrochen).
EOF
)"
  else
    echo "dry-run: skip Finder wait" >"$RUN_DIR/during/finder_note.txt"
  fi

  # USB watch samples during — if still connected
  if [[ "$DRY_RUN" -eq 0 ]]; then
    local i
    for i in 1 2 3 4 5; do
      sleep 1
      ioreg -r -n HomePod -l -w0 2>/dev/null | rg -m1 '"idProduct" = ([0-9]+)' -or '$1' \
        >"$RUN_DIR/during/usb_idproduct_${i}.txt" || echo none >"$RUN_DIR/during/usb_idproduct_${i}.txt"
    done
  fi

  ask_led after
  full_phase_capture after "G3 after Finder procedure"
  echo "NOTE: HomeKit/Pairing loss possible after restore — document re-pairing separately." >>"$OBS_FILE"
}

gate_G4() {
  mkdir -p "$RUN_DIR/during/firmware"
  local manifest="$FIRMWARE_DIR/COMPATIBILITY.md"

  if [[ "$DRY_RUN" -eq 1 ]]; then
    mkdir -p "$FIRMWARE_DIR"
    if [[ ! -f "$manifest" ]]; then
      cat >"$manifest" <<'EOF'
# COMPATIBILITY (dry-run mock)
- Device: AudioAccessory5,1 / B520AP
- mock_a.ipsw — placeholder A
- mock_b.ipsw — placeholder B
EOF
    fi
    echo "mock-a" >"$FIRMWARE_DIR/mock_a.ipsw"
    echo "mock-b" >"$FIRMWARE_DIR/mock_b.ipsw"
  fi

  if [[ ! -d "$FIRMWARE_DIR" ]]; then
    echo "missing_firmware_dir" >"$RUN_DIR/ERRORS.txt"
    die "G4: firmware dir missing: $FIRMWARE_DIR (set HOMEPOD_FIRMWARE_DIR or add firmware/ + COMPATIBILITY.md)"
  fi
  if [[ ! -f "$manifest" ]]; then
    echo "missing_compatibility_doc" >"$RUN_DIR/ERRORS.txt"
    die "G4: missing $manifest — document device type + build mapping first"
  fi

  local -a files=()
  while IFS= read -r -d '' f; do
    files+=("$f")
  done < <(find "$FIRMWARE_DIR" -type f \( -iname '*.ipsw' -o -iname '*.dmg' -o -iname '*.zip' \) -print0 2>/dev/null)

  if [[ ${#files[@]} -lt 2 ]]; then
    echo "need_two_firmware_files" >"$RUN_DIR/ERRORS.txt"
    die "G4: need >=2 firmware files (ipsw/dmg/zip) in $FIRMWARE_DIR (found ${#files[@]})"
  fi

  ask_led before
  full_phase_capture before "G4 before firmware compare context"

  local f
  : >"$RUN_DIR/during/firmware/hashes.sha256"
  for f in "${files[@]}"; do
    shasum -a 256 "$f" | tee -a "$RUN_DIR/during/firmware/hashes.sha256"
  done
  cp "$manifest" "$RUN_DIR/during/firmware/COMPATIBILITY.md"

  pause_enter "G4: Dieses Gate flasht nicht automatisch. Hashes/Manifest sind erfasst. Enter für after-Snapshot."
  ask_led after
  full_phase_capture after "G4 after (no auto flash)"
  echo "G4 does not auto-flash; comparison inventory only unless operator runs restore via G3." >>"$OBS_FILE"
}

# -------------- main --------------

require_tool rg
require_tool shasum
require_tool date

write_metadata
log "RUN_START gate=$GATE run_dir=$RUN_DIR dry_run=$DRY_RUN"
: >"$OBS_FILE"
echo "none" >"$RUN_DIR/ERRORS.txt"

case "$GATE" in
  G0) gate_G0 ;;
  G1) gate_G1 ;;
  G2) gate_G2 ;;
  G3) gate_G3 ;;
  G4) gate_G4 ;;
  *) die "unknown gate" ;;
esac

make_diff
write_checksums
write_readme

# pointer
echo "$RUN_ID" >"$ROOT/evidence/runs/LATEST_GATE.txt"
log "RUN_END gate=$GATE"
echo
echo "Fertig. Evidenz: $RUN_DIR"
echo "README: $RUN_DIR/README.md"
