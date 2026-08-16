#!/usr/bin/env bash
# run_g3_restore_dfu.sh — Plan C / Matrix #22: official Restore + 50ms DFU watch
# Usage: ./tools/run_g3_restore_dfu.sh --autonomous-freigabe
set -euo pipefail
PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:${PATH:-}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PROBE="$ROOT/tools/service_state_probe.sh"
SNAP="$ROOT/tools/capture_state_snapshot.sh"
WATCH="$ROOT/tools/dfu_pid_watch.sh"
AUTO=0
while [[ $# -gt 0 ]]; do
  case "$1" in
    --autonomous-freigabe) AUTO=1; shift ;;
    *) echo "unknown $1"; exit 2 ;;
  esac
done
[[ "$AUTO" -eq 1 ]] || { echo "need --autonomous-freigabe"; exit 2; }

TS="$(date +%Y%m%d_%H%M%S)"
RUN="$ROOT/evidence/runs/${TS}_G3_restore_dfu"
mkdir -p "$RUN"/{before,during,after,post_matrix,logs,diff,watch}
echo "$RUN" >"$ROOT/evidence/runs/LATEST_G3_ESCALATION.txt"
echo "$RUN" >"$ROOT/evidence/runs/LATEST_G3_RESTORE_DFU.txt"
export MASTER_CSV="$RUN/service_timeline.csv"
echo "label,utc,usb_pid,sink,cd_state,ncm_ifaces,ncm_ioreg,airplay_browse,airplay_resolve,airplay_flags,raop_browse,raop_resolve,raop_sf,companion_resolve,companion_port,hap_resolve,hap_port,rtsp_ok" >"$MASTER_CSV"
log(){ printf '[%s] %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$*" | tee -a "$RUN/logs/orchestrator.log"; }

python3 - "$RUN" "$ROOT" <<'PY2'
from pathlib import Path
import sys
run, root = Path(sys.argv[1]), Path(sys.argv[2])
(run/"REASON.md").write_text(f"""# REASON — offizielles restore + DFU-Watch (Plan C / H-DFU-1)

**Freigabe:** docs/INVASIVE_AUTO_ESCALATION.md (2026-07-15, dauerhaft)
**Accept:** I ACCEPT RESTORE RISK — vorab erteilt via --autonomous-freigabe
**Richtung:** User-Auswahl Plan C (2026-07-16)

## Warum jetzt
1. Nichtinvasive Matrix + Soft-Recovery ausgeschöpft.
2. G3 Update (#21) Persistenz: Mac-USB-Gate bleibt (RTSP=0) — Update trennt Policy nicht.
3. H-DFU-4 Soft negativ (kein `0x1227` bei EnterRecovery/SoftExit).
4. Höchster verbleibender Gain: Matrix **#22** Restore + Beobachtung Restore-Zwischenphase auf Consumer-DFU (`0x1227`) mit 50 ms Poll (H-DFU-1).

## Methode
1. BEFORE Snapshot + Probe
2. Parallel: `dfu_pid_watch` (50 ms) über gesamte Finder-Restore-Dauer
3. Finder **HomePod wiederherstellen** (offizielle Apple-Firmware)
4. AFTER + Post-Matrix Mac; Power/Mac2 nach Operator-Cue

Kein unsigned Flash. Kein PutIntoDFU. Kein usbliter8 am Gerät.
""")
(run/"g3_accept.txt").write_text("I ACCEPT RESTORE RISK\n")
(run/"OPERATOR_FINDER.txt").write_text(f"""FINDER RESTORE (offiziell) + DFU-Watch läuft bereits:

1. HomePod im Finder unter Orte wählen (Wohnzimmer (2) / HomePod).
2. **HomePod wiederherstellen** (nicht nur Aktualisieren).
3. Warten bis fertig (RestoreOS `0x12AC` möglich; Setup/Pairing danach).
4. Wenn fertig: echo READY > {root}/evidence/runs/CUE_G3_DONE.txt

Hinweis: DFU-Watch pollt parallel auf PID 0x1227 — Kabel stecken lassen.
""")
print("wrote REASON")
PY2

cp "$ROOT/docs/INVASIVE_AUTO_ESCALATION.md" "$RUN/FREIGABE.md"
cp "$ROOT/docs/H_DFU4_CONSUMER_DFU.md" "$RUN/H_DFU4_CONTEXT.md" 2>/dev/null || true

log "BEFORE snapshot"
bash "$PROBE" "$RUN/before/service" "00_before_restore"
bash "$SNAP" "$RUN/before/snapshot" "before restore" || true

log "Start DFU watch (background, long window)"
# Restore can take 15–40+ min; watch until CUE or max ~45 min
# dfu_pid_watch takes absolute seconds — run in chunks via wrapper
(
  WATCH_ROOT="$RUN/watch"
  mkdir -p "$WATCH_ROOT"
  SEEN=0
  # ~45 min @ 50ms in one process (dfu_pid_watch uses absolute end time)
  bash "$WATCH" 2700 50 >"$WATCH_ROOT/watch_stdout.txt" 2>&1 &
  WPID=$!
  echo "$WPID" >"$WATCH_ROOT/watch.pid"
  # Move nested run into our folder when done — poll for OUT= line
  wait "$WPID" || true
  # Locate newest dfu_pid_watch run and symlink
  LATEST="$(ls -1dt "$ROOT/evidence/runs/"*_dfu_pid_watch 2>/dev/null | head -1 || true)"
  if [[ -n "$LATEST" ]]; then
    ln -sfn "$LATEST" "$WATCH_ROOT/dfu_pid_watch_run"
    cp -f "$LATEST/meta.txt" "$WATCH_ROOT/meta.txt" 2>/dev/null || true
    cp -f "$LATEST/pid_counts.txt" "$WATCH_ROOT/pid_counts.txt" 2>/dev/null || true
    cp -f "$LATEST/DFU_HITS.txt" "$WATCH_ROOT/DFU_HITS.txt" 2>/dev/null || true
    rg -q 'seen_1227=1' "$LATEST/meta.txt" 2>/dev/null && SEEN=1 || SEEN=0
  fi
  echo "seen_1227=$SEEN" >"$WATCH_ROOT/SUMMARY.txt"
) &
WATCH_BG=$!
echo "$WATCH_BG" >"$RUN/watch/bg.pid"
log "DFU watch bg pid=$WATCH_BG"

log "Open Finder"
open -a Finder || true
cat "$RUN/OPERATOR_FINDER.txt" | tee "$RUN/logs/operator_banner.txt"
log "WAIT CUE_G3_DONE (schreibe: echo READY > evidence/runs/CUE_G3_DONE.txt)"
: >"$ROOT/evidence/runs/CUE_G3_DONE.txt"
mkdir -p "$RUN/during"
for i in $(seq 1 540); do
  if rg -q READY "$ROOT/evidence/runs/CUE_G3_DONE.txt" 2>/dev/null; then log "GOT CUE_G3_DONE"; break; fi
  pid_dec="$(ioreg -r -n HomePod -l -w0 2>/dev/null | rg -m1 '"idProduct" = ([0-9]+)' -or '$1' || true)"
  # also catch Apple Mobile Device / RestoreOS without HomePod name
  if [[ -z "$pid_dec" ]]; then
    pid_dec="$(ioreg -p IOUSB -l -w0 2>/dev/null | rg -m1 '"idProduct" = (4784|4737|4780|4647)' -or '$1' || true)"
  fi
  case "$pid_dec" in
    4784) p=0x12B0;; 4737) p=0x1281;; 4780) p=0x12AC;; 4647) p=0x1227;;
    "") p=none;; *) p="dec:$pid_dec";;
  esac
  echo "$(date -u +%Y-%m-%dT%H:%M:%SZ),$p" >>"$RUN/during/usb_poll_5s.csv"
  if [[ "$p" == "0x1227" ]]; then echo "DFU_COARSE $(date -u +%Y-%m-%dT%H:%M:%SZ)" | tee -a "$RUN/during/DFU_COARSE.txt"; fi
  if (( i % 12 == 0 )); then bash "$PROBE" "$RUN/during/probe_$(printf '%03d' "$i")" "during_$i" >/dev/null || true; fi
  sleep 5
done

log "Stop long DFU watch early if still running"
if [[ -f "$RUN/watch/watch.pid" ]]; then
  WP="$(cat "$RUN/watch/watch.pid" 2>/dev/null || true)"
  # The watch is nested; kill the bash dfu_pid_watch child chain carefully
  # Prefer: kill the dfu_pid_watch process tree started under bg
  pkill -f "dfu_pid_watch.sh 2700" 2>/dev/null || true
fi
# Give bg collector a moment
sleep 2

log "AFTER"
bash "$PROBE" "$RUN/after/service" "01_after_restore"
bash "$SNAP" "$RUN/after/snapshot" "after restore" || true

log "POST MATRIX Mac (6 probes)"
for i in 01 02 03 04 05 06; do
  bash "$PROBE" "$RUN/post_matrix/mac_$i" "post_mac_$i"; sleep 10
done

log "WAIT post power — echo READY > evidence/runs/CUE_G3_POST_POWER.txt"
: >"$ROOT/evidence/runs/CUE_G3_POST_POWER.txt"
echo "Mac ab, nur Netzteil, AirPlay ok → echo READY > $ROOT/evidence/runs/CUE_G3_POST_POWER.txt" | tee "$RUN/OPERATOR_POST_POWER.txt"
for i in $(seq 1 180); do
  rg -q READY "$ROOT/evidence/runs/CUE_G3_POST_POWER.txt" 2>/dev/null && break
  sleep 5
done
if rg -q READY "$ROOT/evidence/runs/CUE_G3_POST_POWER.txt" 2>/dev/null; then
  for i in 01 02 03 04 05 06; do bash "$PROBE" "$RUN/post_matrix/power_$i" "post_power_$i"; sleep 10; done
  : >"$ROOT/evidence/runs/CUE_G3_POST_MAC2.txt"
  echo "Mac wieder → echo READY > $ROOT/evidence/runs/CUE_G3_POST_MAC2.txt" | tee "$RUN/OPERATOR_POST_MAC2.txt"
  for i in $(seq 1 180); do rg -q READY "$ROOT/evidence/runs/CUE_G3_POST_MAC2.txt" 2>/dev/null && break; sleep 5; done
  if rg -q READY "$ROOT/evidence/runs/CUE_G3_POST_MAC2.txt" 2>/dev/null; then
    for i in 01 02 03 04; do bash "$PROBE" "$RUN/post_matrix/mac2_$i" "post_mac2_$i"; sleep 10; done
  fi
fi

# Collect watch results
LATEST="$(ls -1dt "$ROOT/evidence/runs/"*_dfu_pid_watch 2>/dev/null | head -1 || true)"
SEEN=0
if [[ -n "$LATEST" ]]; then
  ln -sfn "$LATEST" "$RUN/watch/dfu_pid_watch_run"
  rg -q 'seen_1227=1' "$LATEST/meta.txt" 2>/dev/null && SEEN=1 || SEEN=0
  cp -f "$LATEST/meta.txt" "$RUN/watch/meta.txt" 2>/dev/null || true
  cp -f "$LATEST/pid_counts.txt" "$RUN/watch/pid_counts.txt" 2>/dev/null || true
fi
[[ -f "$RUN/during/DFU_COARSE.txt" ]] && SEEN=1

python3 - "$RUN" "$SEEN" <<'PY2'
from pathlib import Path
import sys
run=Path(sys.argv[1]); seen=sys.argv[2]
csv=(run/"service_timeline.csv").read_text() if (run/"service_timeline.csv").exists() else ""
counts=""
if (run/"watch"/"pid_counts.txt").exists():
    counts=(run/"watch"/"pid_counts.txt").read_text()
(run/"CONCLUSION.md").write_text(f"""# CONCLUSION G3 Restore + DFU-Watch

## H-DFU-1 / Plan C
seen_1227={'YES' if seen=='1' else 'NO (or watch incomplete)'}

### Watch pid_counts
```
{counts}
```

### Service timeline (excerpt)
```
{csv[:4000]}
```

## Labels
- Matrix #22 Restore: ausgeführt (Operator-Finder)
- Consumer-DFU in Restore-Zwischenphase: {'✔ beobachtet' if seen=='1' else '❓ negativ oder nicht erfasst'}
""")
print("CONCLUSION ok seen=", seen)
PY2
log "DONE $RUN seen_1227=$SEEN"
echo "$RUN"
