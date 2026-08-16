#!/usr/bin/env bash
# escalate_official_flash.sh — Snapshot + REASON + Finder Update/Restore + Post-Matrix
# Usage: ./tools/escalate_official_flash.sh --mode update|restore --autonomous-freigabe
set -euo pipefail
PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:${PATH:-}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PROBE="$ROOT/tools/service_state_probe.sh"
SNAP="$ROOT/tools/capture_state_snapshot.sh"
MODE="update"
AUTO=0
while [[ $# -gt 0 ]]; do
  case "$1" in
    --mode) MODE="$2"; shift 2 ;;
    --autonomous-freigabe) AUTO=1; shift ;;
    *) echo "unknown $1"; exit 2 ;;
  esac
done
[[ "$MODE" == "update" || "$MODE" == "restore" ]] || { echo "mode update|restore"; exit 2; }
[[ "$AUTO" -eq 1 ]] || { echo "need --autonomous-freigabe"; exit 2; }

TS="$(date +%Y%m%d_%H%M%S)"
RUN="$ROOT/evidence/runs/${TS}_G3_${MODE}_escalation"
mkdir -p "$RUN"/{before,during,after,post_matrix,logs,diff}
echo "$RUN" >"$ROOT/evidence/runs/LATEST_G3_ESCALATION.txt"
export MASTER_CSV="$RUN/service_timeline.csv"
echo "label,utc,usb_pid,sink,cd_state,ncm_ifaces,ncm_ioreg,airplay_browse,airplay_resolve,airplay_flags,raop_browse,raop_resolve,raop_sf,companion_resolve,companion_port,hap_resolve,hap_port,rtsp_ok" >"$MASTER_CSV"
log(){ printf '[%s] %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$*" | tee -a "$RUN/logs/orchestrator.log"; }

python3 - "$RUN" "$MODE" "$ROOT" <<'PY2'
from pathlib import Path
import sys
run, mode, root = Path(sys.argv[1]), sys.argv[2], Path(sys.argv[3])
(run/"REASON.md").write_text(f"""# REASON — offizielles {mode}

**Freigabe:** docs/INVASIVE_AUTO_ESCALATION.md (2026-07-15, dauerhaft)
**Accept:** I ACCEPT RESTORE RISK — vorab erteilt via --autonomous-freigabe

## Warum jetzt
1. Nichtinvasive Laufzeitmatrix weitgehend DONE.
2. Lokales IPSW ~1.4G abgeschnitten (Soll ~3.9GiB) — Device-Binary-Analyse gescheitert.
3. Soft-Hebel ändern RTSP-Gate nicht.
4. Höchster Matrix-Gewinn: #{'21' if mode=='update' else '22'} + Persistenz der USB→RTSP-Policy nach Image-Schreiben; danach Post-Matrix-Diff.

## Methode
Offizielle Apple-Firmware über Finder ({mode}). Kein unsigned Flash.
""")
(run/"g3_accept.txt").write_text("I ACCEPT RESTORE RISK\n")
(run/"OPERATOR_FINDER.txt").write_text(f"""FINDER {mode.upper()} (offiziell):
1. HomePod Wohnzimmer (2) im Finder unter Orte wählen.
2. UPDATE: Aktualisieren — oder RESTORE: HomePod wiederherstellen.
3. Warten bis fertig.
4. Dann: echo READY > {root}/evidence/runs/CUE_G3_DONE.txt
""")
print("wrote REASON")
PY2

log "BEFORE snapshot"
bash "$PROBE" "$RUN/before/service" "00_before_${MODE}"
bash "$SNAP" "$RUN/before/snapshot" "before ${MODE}" || true
cp "$ROOT/docs/INVASIVE_AUTO_ESCALATION.md" "$RUN/FREIGABE.md"

log "Open Finder"
open -a Finder || true
cat "$RUN/OPERATOR_FINDER.txt"
log "WAIT CUE_G3_DONE"
: >"$ROOT/evidence/runs/CUE_G3_DONE.txt"
mkdir -p "$RUN/during"
for i in $(seq 1 360); do
  if rg -q READY "$ROOT/evidence/runs/CUE_G3_DONE.txt" 2>/dev/null; then log "GOT CUE_G3_DONE"; break; fi
  pid_dec="$(ioreg -r -n HomePod -l -w0 2>/dev/null | rg -m1 '"idProduct" = ([0-9]+)' -or '$1' || true)"
  case "$pid_dec" in 4784) p=0x12B0;; 4737) p=0x1281;; 4647) p=0x1227;; "") p=none;; *) p="dec:$pid_dec";; esac
  echo "$(date -u +%Y-%m-%dT%H:%M:%SZ),$p" >>"$RUN/during/usb_poll.csv"
  if (( i % 20 == 0 )); then bash "$PROBE" "$RUN/during/probe_$(printf '%03d' "$i")" "during_$i" >/dev/null || true; fi
  sleep 5
done

log "AFTER"
bash "$PROBE" "$RUN/after/service" "01_after_${MODE}"
bash "$SNAP" "$RUN/after/snapshot" "after ${MODE}" || true

log "POST MATRIX Mac"
for i in 01 02 03 04 05 06; do
  bash "$PROBE" "$RUN/post_matrix/mac_$i" "post_mac_$i"; sleep 10
done

log "WAIT post power CUE_G3_POST_POWER"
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

python3 - "$RUN" <<'PY2'
from pathlib import Path
import sys
run=Path(sys.argv[1])
csv=(run/"service_timeline.csv").read_text()
(run/"CONCLUSION.md").write_text("# CONCLUSION G3\n\n"+csv)
print("CONCLUSION ok")
PY2
log "DONE $RUN"
echo "$RUN"
