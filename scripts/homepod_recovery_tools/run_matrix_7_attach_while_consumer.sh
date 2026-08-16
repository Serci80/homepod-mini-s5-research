#!/usr/bin/env bash
# run_matrix_7_attach_while_consumer.sh — #7 Attach während Consumer-Betrieb
set -euo pipefail
PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:${PATH:-}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PROBE="$ROOT/tools/service_state_probe.sh"
TS="$(date +%Y%m%d_%H%M%S)"
RUN="$ROOT/evidence/runs/${TS}_matrix7_attach_consumer"
mkdir -p "$RUN"/{logs,samples}
echo "$RUN" >"$ROOT/evidence/runs/LATEST_MATRIX7.txt"
export MASTER_CSV="$RUN/service_timeline.csv"
echo "label,utc,usb_pid,sink,cd_state,ncm_ifaces,ncm_ioreg,airplay_browse,airplay_resolve,airplay_flags,raop_browse,raop_resolve,raop_sf,companion_resolve,companion_port,hap_resolve,hap_port,rtsp_ok" >"$MASTER_CSV"
log(){ printf '[%s] %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$*" | tee -a "$RUN/logs/orchestrator.log"; }
wait_ready(){
  local f="$1" msg="$2"
  : >"$f"
  log "WAIT $msg → echo READY > $f"
  echo "$msg" | tee "$RUN/OPERATOR_NOTES.txt"
  while ! rg -q 'READY' "$f" 2>/dev/null; do sleep 2; done
  log "GOT READY $f"
}

log "baseline"
bash "$PROBE" "$RUN/samples/00_baseline" "00_baseline"

cat >"$RUN/OPERATOR_INSTRUCTIONS.txt" <<'EOI'
#7 Attach während Consumer-Betrieb
1. Mac-USB ab, Apple-Netzteil an, warten bis AirPlay funktioniert.
2. Schreibe: attach7 power
3. Optional Musik/AirPlay laufen lassen.
4. DANN Mac-USB dazu stecken (notiere ob Netzteil bleibt).
5. Schreibe: attach7 mac
EOI
cat "$RUN/OPERATOR_INSTRUCTIONS.txt"

wait_ready "$ROOT/evidence/runs/CUE_7_POWER_READY.txt" "Power-only + Consumer AirPlay bereit"
bash "$PROBE" "$RUN/samples/01_power_consumer" "01_power_consumer"

wait_ready "$ROOT/evidence/runs/CUE_7_MAC_ATTACHED.txt" "Mac während Consumer attached"
for i in 01 02 03 04 05 06 07 08; do
  bash "$PROBE" "$RUN/samples/02_attach_$i" "02_attach_$i"
  sleep 8
done
bash "$PROBE" "$RUN/samples/03_final" "03_final"

python3 - <<PY
from pathlib import Path
run=Path(open("$ROOT/evidence/runs/LATEST_MATRIX7.txt").read().strip())
rows=(run/"service_timeline.csv").read_text()
(run/"CONCLUSION.md").write_text("# CONCLUSION #7\n\n"+rows)
open(run/"STATUS.md","w").write("# Matrix7\n"+rows)
print(rows)
PY
log "DONE $RUN"
echo "$RUN"
