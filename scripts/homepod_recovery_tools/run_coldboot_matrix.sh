#!/usr/bin/env bash
# run_coldboot_matrix.sh — Pflichtmatrix #5 / #6
# Operator cues:
#   phase5: write Cue file or press Enter after "kalt5-powered"
#   phase6: same for Mac USB
#
# Usage:
#   ./tools/run_coldboot_matrix.sh 5          # interactive (Enter cues)
#   ./tools/run_coldboot_matrix.sh 5 --wait-file
#   ./tools/run_coldboot_matrix.sh 6
#
# --wait-file: blocks until evidence/runs/COLD_CUE_<phase>.txt contains READY
set -euo pipefail
PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:${PATH:-}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PROBE="$ROOT/tools/service_state_probe.sh"
SAMPLER="$ROOT/tools/g5b_timing_sampler.sh"
PHASE="${1:?phase 5 or 6}"
WAIT_FILE=0
SETTLE_SEC="${SETTLE_SEC:-120}"
SAMPLE_SEC="${SAMPLE_SEC:-180}"
INTERVAL="${INTERVAL:-25}"
shift || true
while [[ $# -gt 0 ]]; do
  case "$1" in
    --wait-file) WAIT_FILE=1; shift ;;
    --settle) SETTLE_SEC="$2"; shift 2 ;;
    --sample) SAMPLE_SEC="$2"; shift 2 ;;
    *) echo "unknown $1"; exit 2 ;;
  esac
done
[[ "$PHASE" == "5" || "$PHASE" == "6" ]] || { echo "phase must be 5 or 6"; exit 2; }

TS="$(date +%Y%m%d_%H%M%S)"
RUN="$ROOT/evidence/runs/${TS}_coldboot_${PHASE}"
mkdir -p "$RUN"/{pre,post,logs}
echo "$RUN" >"$ROOT/evidence/runs/LATEST_COLDBOOT.txt"
export MASTER_CSV="$RUN/service_timeline.csv"
echo "label,utc,usb_pid,sink,cd_state,ncm_ifaces,ncm_ioreg,airplay_browse,airplay_resolve,airplay_flags,raop_browse,raop_resolve,raop_sf,companion_resolve,companion_port,hap_resolve,hap_port,rtsp_ok" >"$MASTER_CSV"

log() { printf '[%s] %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$*" | tee -a "$RUN/logs/orchestrator.log"; }

probe() {
  local label="$1"
  bash "$PROBE" "$RUN/post/$label" "$label"
}

wait_cue() {
  local msg="$1" cuefile="$2"
  log "WAITING: $msg"
  cat >"$RUN/OPERATOR_INSTRUCTIONS.txt" <<EOF
# Kaltboot Matrix #$PHASE
$msg

Wenn bereit, entweder:
  - Enter in diesem Terminal, ODER
  - echo READY > $cuefile
EOF
  cat "$RUN/OPERATOR_INSTRUCTIONS.txt"
  if [[ "$WAIT_FILE" -eq 1 ]]; then
    : >"$cuefile"
    while true; do
      if [[ -f "$cuefile" ]] && rg -q 'READY' "$cuefile" 2>/dev/null; then
        log "cuefile READY"
        break
      fi
      sleep 2
    done
  else
    read -r -p "Enter wenn fertig… " _
  fi
}

{
  echo "# Coldboot #$PHASE"
  echo "start_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "settle_sec=$SETTLE_SEC sample_sec=$SAMPLE_SEC"
  if [[ "$PHASE" == "5" ]]; then
    echo "mode=power_only_after_cold"
  else
    echo "mode=mac_usb_after_cold"
  fi
} | tee "$RUN/STATUS.md"

log "PRE probe (current state before operator cold boot)"
bash "$PROBE" "$RUN/pre/00_before_operator" "00_before_operator" || true

if [[ "$PHASE" == "5" ]]; then
  wait_cue "$(cat <<'EOF'
SCHRITTE #5 Kaltboot Netzteil:
1. ALLE Stromquellen trennen (Mac-USB UND Netzteil).
2. Mindestens 20 Sekunden warten (LED tot / kein USB).
3. NUR Apple-Netzteil stecken — KEIN Mac-USB.
4. Warten bis Pod bootet (LED/Ton ok).
5. Danach Enter / READY.
EOF
)" "$ROOT/evidence/runs/COLD_CUE_5.txt"
else
  wait_cue "$(cat <<'EOF'
SCHRITTE #6 Kaltboot Mac:
1. ALLE Stromquellen trennen (Mac-USB UND Netzteil).
2. Mindestens 20 Sekunden warten.
3. NUR Mac-USB stecken — KEIN separates Netzteil.
4. Warten bis Pod bootet / USB erscheint.
5. Danach Enter / READY.
EOF
)" "$ROOT/evidence/runs/COLD_CUE_6.txt"
fi

log "Immediate probe after operator READY"
probe "01_immediate_after_power"
log "Settle ${SETTLE_SEC}s with mid probes"
sleep $(( SETTLE_SEC / 2 ))
probe "02_settle_mid"
sleep $(( SETTLE_SEC - SETTLE_SEC / 2 ))
probe "03_settle_end"

log "Timed sampler ${SAMPLE_SEC}s"
PHASE_LABEL="COLD${PHASE}"
if [[ -x "$SAMPLER" ]]; then
  bash "$SAMPLER" "$RUN/timeline" "$PHASE_LABEL" "$SAMPLE_SEC" "$INTERVAL" || true
fi
probe "04_after_sampler"

# Functional RTSP already in probe; write conclusion stub
PHASE_NUM="$PHASE"
END_UTC="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
python3 - <<PY
from pathlib import Path
run=Path("$RUN")
phase="$PHASE_NUM"
end_utc="$END_UTC"
rows=list((run/"service_timeline.csv").read_text().strip().splitlines())
(run/"TIMELINE.txt").write_text("\n".join(rows)+"\n")
summary=f"""
## Ergebnis Coldboot #{phase}
probes={max(0, len(rows)-1)}
final_row={rows[-1] if rows else 'n/a'}
end_utc={end_utc}
"""
open(run/"STATUS.md","a").write(summary)
print(summary)
PY

log "DONE $RUN"
echo "$RUN"
