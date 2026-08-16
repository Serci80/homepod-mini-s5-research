#!/usr/bin/env bash
# run_hdfu4_recovery_watch.sh — H-DFU-4 soft path: EnterRecovery + SoftExit while watching for 0x1227
# Does NOT call PutIntoDFU.
set -euo pipefail
PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:${PATH:-}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
UDID="${UDID:-}"  # required: export UDID=<YOUR_UDID>
ENTER=""
EXITB=""
for c in \
  "$ROOT/../LunaPod_Export/tools/enter_recovery_once" \
  "/Users/<USER>/Desktop/LunaPod_Export/tools/enter_recovery_once"; do
  [[ -x "$c" ]] && ENTER="$c" && break
done
for c in \
  "$ROOT/../LunaPod_Export/tools/exit_recovery_once" \
  "/Users/<USER>/Desktop/LunaPod_Export/tools/exit_recovery_once"; do
  [[ -x "$c" ]] && EXITB="$c" && break
done
[[ -n "$ENTER" ]] || { echo "enter_recovery_once missing"; exit 1; }

TS="$(date +%Y%m%d_%H%M%S)"
RUN="$ROOT/evidence/runs/${TS}_hdfu4_recovery_dfu_watch"
mkdir -p "$RUN"/{logs,watch}
echo "$RUN" >"$ROOT/evidence/runs/LATEST_HDFU4.txt"
WATCH="$ROOT/tools/dfu_pid_watch.sh"

log(){ printf '[%s] %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$*" | tee -a "$RUN/logs/orchestrator.log"; }

{
  echo "# H-DFU-4 Soft Experiment"
  echo "hypothesis=Consumer USB DFU 0x1227 appears during EnterRecovery/SoftExit window"
  echo "forbidden=PutIntoDFU"
  echo "enter=$ENTER"
  echo "exit=$EXITB"
  echo "start_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
} | tee "$RUN/PROTOCOL.md"

# baseline pid
ioreg -r -n HomePod -l -w0 2>/dev/null | rg -m1 '"idProduct" = ([0-9]+)' -or '$1' | tee "$RUN/before_idproduct.txt" || echo none >"$RUN/before_idproduct.txt"

log "start dfu_pid_watch 120s @ 50ms background"
bash "$WATCH" 120 50 >"$RUN/watch/watch_stdout.txt" 2>&1 &
WPID=$!
echo "$WPID" >"$RUN/watch/watch.pid"
# give watch a moment
sleep 2

log "EnterRecovery send-once"
set +e
"$ENTER" send-once "$UDID" >"$RUN/logs/enter_stdout.txt" 2>"$RUN/logs/enter_stderr.txt"
echo $? | tee "$RUN/logs/enter_exit.txt"
set -e

# dwell in whatever state we get
sleep 25

if [[ -n "$EXITB" ]]; then
  log "SoftExit send-once"
  set +e
  "$EXITB" send-once "$UDID" >"$RUN/logs/exit_stdout.txt" 2>"$RUN/logs/exit_stderr.txt"
  echo $? | tee "$RUN/logs/exit_exit.txt"
  set -e
else
  echo "no exit binary" | tee "$RUN/logs/exit_skipped.txt"
fi

log "wait for watch to finish"
wait "$WPID" || true

# link latest watch outdir from stdout
WOUT="$(rg -m1 '^OUT=' -or '$1' "$RUN/watch/watch_stdout.txt" || true)"
if [[ -z "$WOUT" ]]; then
  WOUT="$(ls -dt "$ROOT/evidence/runs/"*_dfu_pid_watch 2>/dev/null | head -1 || true)"
fi
echo "watch_out=$WOUT" | tee -a "$RUN/PROTOCOL.md"
if [[ -n "$WOUT" && -d "$WOUT" ]]; then
  cp -a "$WOUT/meta.txt" "$WOUT/pid_counts.txt" "$RUN/watch/" 2>/dev/null || true
  [[ -f "$WOUT/DFU_HITS.txt" ]] && cp "$WOUT/DFU_HITS.txt" "$RUN/watch/" || echo "no DFU_HITS" >"$RUN/watch/DFU_HITS.txt"
  cp "$WOUT/poll.csv" "$RUN/watch/poll.csv" 2>/dev/null || true
fi

python3 - <<PY
from pathlib import Path
run=Path("$RUN")
meta=(run/"watch/meta.txt").read_text() if (run/"watch/meta.txt").exists() else ""
counts=(run/"watch/pid_counts.txt").read_text() if (run/"watch/pid_counts.txt").exists() else ""
hits=(run/"watch/DFU_HITS.txt").read_text() if (run/"watch/DFU_HITS.txt").exists() else ""
seen="seen_1227=1" in meta or "DFU_SEEN" in hits
# also scan poll
poll=(run/"watch/poll.csv").read_text() if (run/"watch/poll.csv").exists() else ""
if "0x1227" in poll:
    seen=True
verdict = "POSITIV — 0x1227 beobachtet" if seen else "NEGATIV — kein 0x1227 im Soft-Fenster"
label = "✔ bestätigt (DFU erreichbar soft)" if seen else "⚠ H-DFU-4 bleibt offen / Soft-Pfad negativ"
concl=f"""# CONCLUSION H-DFU-4 Soft (Recovery watch)

## Experiment
EnterRecovery → ~25s dwell → SoftExit, parallel dfu_pid_watch 120s @ 50ms.
PutIntoDFU: **nicht** aufgerufen.

## Ergebnis
**{verdict}**

### Watch meta
{meta}

### PID counts
{counts}

### DFU hits
{hits or '(none)'}

## Label
{label}

## Einordnung
Soft EnterRecovery/Exit erzeugt auf diesem Gerät historisch Recovery `0x1281` / BootedOS `0x12B0`.
Fehlen von `0x1227` hier **widerlegt nicht** absolute Unmöglichkeit von DFU — nur: **dieser Soft-Pfad exponiert kein Consumer-USB-DFU**.
"""
(run/"CONCLUSION.md").write_text(concl)
print(concl)
PY
log "DONE $RUN"
echo "$RUN"
