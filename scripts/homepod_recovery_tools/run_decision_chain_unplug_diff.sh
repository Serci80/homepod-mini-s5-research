#!/usr/bin/env bash
# High-res Lockdown+Service probe across Unplug→Power→Replug — fills FEHLT #2
# Cues:
#   CUE_DC_UNPLUGGED.txt READY = USB weg, nur Netzteil (RTSP erwartet offen)
#   CUE_DC_REPLUGGED.txt READY = Mac wieder dran
set -euo pipefail
PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:${PATH:-}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PROBE="$ROOT/tools/service_state_probe.sh"
UDID="${UDID:-}"  # required: export UDID=<YOUR_UDID>
TS="$(date +%Y%m%d_%H%M%S)"
RUN="$ROOT/evidence/runs/${TS}_decision_chain_unplug_diff"
mkdir -p "$RUN"/{logs,lockdown,samples}
echo "$RUN" >"$ROOT/evidence/runs/LATEST_DC_UNPLUG.txt"
export MASTER_CSV="$RUN/service_timeline.csv"
echo "label,utc,usb_pid,sink,cd_state,ncm_ifaces,ncm_ioreg,airplay_browse,airplay_resolve,airplay_flags,raop_browse,raop_resolve,raop_sf,companion_resolve,companion_port,hap_resolve,hap_port,rtsp_ok" >"$MASTER_CSV"
log(){ printf '[%s] %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$*" | tee -a "$RUN/logs/orchestrator.log"; }
wait_ready(){ local f="$1"; : >"$f"; log "WAIT READY → $f"; while ! rg -q READY "$f" 2>/dev/null; do sleep 1; done; log "GOT $f"; }

lockdown_snap(){
  local dest="$1"
  mkdir -p "$dest"
  set +e
  if command -v ideviceinfo >/dev/null 2>&1; then
    ideviceinfo -u "$UDID" >"$dest/ideviceinfo.txt" 2>&1
    ideviceinfo -u "$UDID" -q com.apple.mobile.battery >"$dest/battery.txt" 2>&1
    ideviceinfo -u "$UDID" -k HostAttached >"$dest/HostAttached.txt" 2>&1
    ideviceinfo -u "$UDID" -k TrustedHostAttached >"$dest/TrustedHostAttached.txt" 2>&1
    ideviceinfo -u "$UDID" -k ExternalConnected >"$dest/ExternalConnected.txt" 2>&1
  fi
  # prefer project lockdown sweep if present
  SWEEP=""
  for c in "$ROOT/../LunaPod_Export/tools/lockdown_domain_sweep" \
           "/Users/<USER>/Desktop/LunaPod_Export/tools/lockdown_domain_sweep" \
           "$ROOT/tools/lockdown_domain_sweep"; do
    [[ -x "$c" ]] && SWEEP="$c" && break
  done
  if [[ -n "$SWEEP" ]]; then
    "$SWEEP" "$UDID" "$dest/sweep" >"$dest/sweep_log.txt" 2>&1 || true
  fi
  set -e
}

# Start host log stream in background for whole run
log stream --style compact --predicate 'subsystem CONTAINS "AirPlay" OR process == "sharingd" OR process CONTAINS "remoted" OR process CONTAINS "usbmux" OR composedMessage CONTAINS "HomePod" OR composedMessage CONTAINS "AirTunes" OR composedMessage CONTAINS "7000"' \
  >"$RUN/logs/host_log_stream.txt" 2>&1 &
LOGPID=$!
echo $LOGPID >"$RUN/logs/logstream.pid"

log "01 Mac-USB baseline"
bash "$PROBE" "$RUN/samples/01_mac_baseline" "01_mac_baseline"
lockdown_snap "$RUN/lockdown/01_mac"

cat >"$RUN/OPERATOR.txt" <<'EOI'
ENTSCHEIDUNGSKETTE — Unplug-Diff:
1. Mac-USB abziehen, nur Apple-Netzteil, warten bis AirPlay wieder geht.
2. Schreibe: dc unplug
3. Warte auf Messung (~1 min).
4. Mac-USB wieder stecken.
5. Schreibe: dc replug
EOI
cat "$RUN/OPERATOR.txt"

wait_ready "$ROOT/evidence/runs/CUE_DC_UNPLUGGED.txt"
# high-res burst power
for i in 01 02 03 04 05 06; do
  bash "$PROBE" "$RUN/samples/02_power_$i" "02_power_$i"
  lockdown_snap "$RUN/lockdown/02_power_$i"
  sleep 5
done

wait_ready "$ROOT/evidence/runs/CUE_DC_REPLUGGED.txt"
for i in 01 02 03 04 05 06 07 08; do
  bash "$PROBE" "$RUN/samples/03_replug_$i" "03_replug_$i"
  lockdown_snap "$RUN/lockdown/03_replug_$i"
  sleep 5
done

kill "$LOGPID" 2>/dev/null || true
# Diff lockdown HostAttached etc.
python3 - <<'PY'
from pathlib import Path
import re
run=Path(open("/Users/<USER>/Desktop/HomePod_Recovery_Research/evidence/runs/LATEST_DC_UNPLUG.txt").read().strip())
csv=(run/"service_timeline.csv").read_text()
# extract HostAttached files
rows=[]
for p in sorted((run/"lockdown").rglob("HostAttached.txt")):
    rows.append(f"{p.relative_to(run)}: {p.read_text().strip()}")
concl=f"""# CONCLUSION decision_chain_unplug_diff

## service_timeline
{csv}

## HostAttached snapshots
{chr(10).join(rows) if rows else '(ideviceinfo missing or empty)'}

## Labels
Compare RTSP vs HostAttached/ExternalConnected across mac→power→replug.
If RTSP flips but HostAttached always true when USB present only → confirms composite USB-host state not single soft flag.
"""
(run/"CONCLUSION.md").write_text(concl)
print(concl)
PY
log "DONE $RUN"
echo "$RUN"
