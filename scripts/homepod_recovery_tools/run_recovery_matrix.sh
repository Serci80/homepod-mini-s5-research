#!/usr/bin/env bash
# run_recovery_matrix.sh — Pflichtmatrix #18–20
# Nach JEDEM Zustandswechsel: service_state_probe (USB+NCM+CoreDevice+Browse+Resolve+Companion+HAP+RTSP)
#
# Usage:
#   ./tools/run_recovery_matrix.sh --accept
#   ./tools/run_recovery_matrix.sh --dry-run
#   ./tools/run_recovery_matrix.sh --accept --dwell 90
set -euo pipefail
PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:${PATH:-}"

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PROBE="$ROOT/tools/service_state_probe.sh"
SNAPSHOT="$ROOT/tools/capture_state_snapshot.sh"
UDID="${UDID:-}"  # required: export UDID=<YOUR_UDID>
ACCEPT=0
DRY_RUN=0
DWELL_SEC="${DWELL_SEC:-90}"
POLL_SEC=2
POLL_MAX=30

ENTER_BIN=""
EXIT_BIN=""
for c in \
  "$ROOT/tools/enter_recovery_once" \
  "$ROOT/bin/enter_recovery_once" \
  "/Users/<USER>/Desktop/LunaPod_Export/tools/enter_recovery_once"
do
  [[ -x "$c" ]] && ENTER_BIN="$c" && break
done
for c in \
  "$ROOT/tools/exit_recovery_once" \
  "$ROOT/bin/exit_recovery_once" \
  "/Users/<USER>/Desktop/LunaPod_Export/tools/exit_recovery_once"
do
  [[ -x "$c" ]] && EXIT_BIN="$c" && break
done

while [[ $# -gt 0 ]]; do
  case "$1" in
    --accept) ACCEPT=1; shift ;;
    --dry-run) DRY_RUN=1; shift ;;
    --dwell) DWELL_SEC="$2"; shift 2 ;;
    --udid) UDID="$2"; shift 2 ;;
    -h|--help)
      echo "Usage: $0 --accept [--dwell SEC] [--udid UDID]"
      echo "       $0 --dry-run"
      exit 0
      ;;
    *) echo "unknown arg: $1"; exit 2 ;;
  esac
done

if [[ "$ACCEPT" -ne 1 && "$DRY_RUN" -ne 1 ]]; then
  echo "Refuse: need --accept (live EnterRecovery) or --dry-run"
  exit 2
fi

TS="$(date +%Y%m%d_%H%M%S)"
RUN="$ROOT/evidence/runs/${TS}_G2_recovery_matrix"
mkdir -p "$RUN"/{phases,logs}
echo "$RUN" >"$ROOT/evidence/runs/LATEST_RECOVERY.txt"
export MASTER_CSV="$RUN/service_timeline.csv"
export UDID

log() { printf '[%s] %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$*" | tee -a "$RUN/logs/orchestrator.log"; }

probe() {
  local label="$1"
  local dest="$RUN/phases/$label"
  mkdir -p "$dest"
  log "PROBE begin label=$label"
  if [[ "$DRY_RUN" -eq 1 ]]; then
    mkdir -p "$dest"
    echo "dry-run probe $label" | tee "$dest/SUMMARY.txt"
    echo "$label,$(date -u +%Y-%m-%dT%H:%M:%SZ),dry,na,na,0,0,0,0,,0,0,,0,,0,,0" >>"$MASTER_CSV"
    return 0
  fi
  bash "$PROBE" "$dest" "$label"
  log "PROBE end label=$label :: $(tr '\n' ' ' <"$dest/SUMMARY.txt" | head -c 400)"
}

usb_pid_now() {
  local pid_dec usb_pid
  pid_dec="$(ioreg -r -n HomePod -l -w0 2>/dev/null | rg -m1 '"idProduct" = ([0-9]+)' -or '$1' || true)"
  case "$pid_dec" in
    4784) echo 0x12B0 ;;
    4737) echo 0x1281 ;;
    4647) echo 0x1227 ;;
    "") echo none ;;
    *) echo "dec:$pid_dec" ;;
  esac
}

{
  echo "# Recovery matrix with per-transition service probes"
  echo "start_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "udid=$UDID"
  echo "dwell_sec=$DWELL_SEC"
  echo "dry_run=$DRY_RUN"
  echo "enter_bin=$ENTER_BIN"
  echo "exit_bin=$EXIT_BIN"
  echo "protocol=USB+NCM+CoreDevice+Browse+Resolve+Companion+HAP+RTSP after each transition"
} | tee "$RUN/STATUS.md"

# Seed CSV header via first probe's MASTER_CSV logic
: >"$MASTER_CSV"
echo "label,utc,usb_pid,sink,cd_state,ncm_ifaces,ncm_ioreg,airplay_browse,airplay_resolve,airplay_flags,raop_browse,raop_resolve,raop_sf,companion_resolve,companion_port,hap_resolve,hap_port,rtsp_ok" >"$MASTER_CSV"

log "=== T0 BEFORE (BootedOS expected) ==="
probe "01_before_bootedos"
if [[ -x "$SNAPSHOT" && "$DRY_RUN" -eq 0 ]]; then
  bash "$SNAPSHOT" "$RUN/phases/01_before_bootedos/snapshot" "before EnterRecovery" || true
fi

log "=== T1 EnterRecovery ==="
mkdir -p "$RUN/phases/02_enter"
if [[ "$DRY_RUN" -eq 1 ]]; then
  echo "dry-run EnterRecovery" | tee "$RUN/phases/02_enter/enter.log"
else
  [[ -n "$ENTER_BIN" ]] || { log "FATAL: enter_recovery_once missing"; exit 1; }
  set +e
  "$ENTER_BIN" send-once "$UDID" \
    >"$RUN/phases/02_enter/stdout.txt" \
    2>"$RUN/phases/02_enter/stderr.txt"
  echo $? | tee "$RUN/phases/02_enter/exit.txt"
  set -e
fi

log "=== T2 Poll until Recovery PID or timeout ==="
rec_seen=0
prev_pid="$(usb_pid_now)"
echo "poll_start_pid=$prev_pid" >"$RUN/phases/02_enter/poll_meta.txt"
for i in $(seq 1 "$POLL_MAX"); do
  sleep "$POLL_SEC"
  cur="$(usb_pid_now)"
  echo "$i,$cur" | tee -a "$RUN/phases/02_enter/poll.csv"
  if [[ "$cur" != "$prev_pid" ]]; then
    log "USB PID change $prev_pid -> $cur — immediate service probe"
    probe "03_usb_change_${prev_pid}_to_${cur}"
    prev_pid="$cur"
  fi
  if [[ "$cur" == "0x1281" ]]; then
    rec_seen=1
    log "Recovery PID 0x1281 observed at poll=$i"
    probe "04_recovery_first_seen"
    break
  fi
done

if [[ "$rec_seen" -eq 0 ]]; then
  log "WARN: Recovery PID not observed within poll window — probe anyway"
  probe "04_recovery_NOT_seen_timeout"
fi

log "=== T3 Recovery dwell ${DWELL_SEC}s ==="
# mid-dwell + end
if [[ "$DWELL_SEC" -gt 30 ]]; then
  sleep $(( DWELL_SEC / 2 ))
  probe "05_recovery_mid_dwell"
  sleep $(( DWELL_SEC - DWELL_SEC / 2 ))
else
  sleep "$DWELL_SEC"
fi
probe "06_recovery_end_dwell"

log "=== T4 Soft exit attempt ==="
mkdir -p "$RUN/phases/07_exit"
if [[ "$DRY_RUN" -eq 1 ]]; then
  echo "dry-run soft exit" | tee "$RUN/phases/07_exit/exit.log"
elif [[ -n "$EXIT_BIN" ]]; then
  set +e
  "$EXIT_BIN" send-once "$UDID" \
    >"$RUN/phases/07_exit/stdout.txt" \
    2>"$RUN/phases/07_exit/stderr.txt"
  echo $? | tee "$RUN/phases/07_exit/exit.txt"
  set -e
else
  echo "exit_recovery_once missing" | tee "$RUN/phases/07_exit/skipped.txt"
fi

log "=== T5 Post-exit USB watch + probes on change ==="
prev_pid="$(usb_pid_now)"
probe "08_immediate_after_soft_exit"
for i in $(seq 1 20); do
  sleep 3
  cur="$(usb_pid_now)"
  echo "$i,$cur" | tee -a "$RUN/phases/07_exit/poll.csv"
  if [[ "$cur" != "$prev_pid" ]]; then
    log "USB PID change after exit $prev_pid -> $cur"
    probe "09_postexit_change_${prev_pid}_to_${cur}"
    prev_pid="$cur"
  fi
  if [[ "$cur" == "0x12B0" ]]; then
    log "BootedOS returned"
    probe "10_bootedos_returned"
    break
  fi
done

final_pid="$(usb_pid_now)"
probe "11_final"

{
  echo
  echo "## Ergebnis"
  echo "final_usb_pid=$final_pid"
  echo "rec_seen=$rec_seen"
  echo "timeline=$MASTER_CSV"
  if [[ "$final_pid" == "0x1281" ]]; then
    echo "STUCK_IN_RECOVERY=1"
    echo "NEXT: Finder Update/Restore (Matrix #20/#21/#22) — Soft-Exit failed"
  elif [[ "$final_pid" == "0x12B0" ]]; then
    echo "STUCK_IN_RECOVERY=0"
    echo "BootedOS back — compare service_timeline rows before vs final"
  else
    echo "STUCK_IN_RECOVERY=unknown"
    echo "final pid unexpected: $final_pid"
  fi
  echo "end_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
} | tee -a "$RUN/STATUS.md"

# compact human table from CSV
{
  echo "# Service timeline"
  column -t -s, "$MASTER_CSV" 2>/dev/null || cat "$MASTER_CSV"
} >"$RUN/TIMELINE.txt"

log "DONE run=$RUN"
echo "$RUN"
