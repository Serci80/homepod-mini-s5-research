#!/bin/zsh
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/env_mobile.sh
UDID="${UDID:-}"  # required: export UDID=<YOUR_UDID>
LOGDIR="evidence/runs/$(date +%Y%m%d_%H%M%S)_syslog_probe"
mkdir -p "$LOGDIR"
export PYTHONWARNINGS=ignore

echo "== lockdown get ==" | tee "$LOGDIR/meta.txt"
pymobiledevice3 lockdown get --udid "$UDID" 2>&1 | tee "$LOGDIR/lockdown_get.txt" | head -40

echo "== lockdown list-services (if available) ==" | tee -a "$LOGDIR/meta.txt"
pymobiledevice3 lockdown --help 2>&1 | head -40 | tee "$LOGDIR/lockdown_help.txt"

echo "== try syslog live-old 8s ==" | tee -a "$LOGDIR/meta.txt"
pymobiledevice3 syslog live-old --udid "$UDID" >"$LOGDIR/live_old.log" 2>&1 &
PID=$!
sleep 8
kill "$PID" 2>/dev/null || true
wait "$PID" 2>/dev/null || true
wc -c "$LOGDIR/live_old.log" | tee -a "$LOGDIR/meta.txt"
head -c 500 "$LOGDIR/live_old.log" | xxd | head -20 | tee -a "$LOGDIR/meta.txt"

echo "== try syslog live 8s ==" | tee -a "$LOGDIR/meta.txt"
pymobiledevice3 syslog live --udid "$UDID" --format json >"$LOGDIR/live_json.log" 2>&1 &
PID=$!
sleep 8
kill "$PID" 2>/dev/null || true
wait "$PID" 2>/dev/null || true
wc -c "$LOGDIR/live_json.log" | tee -a "$LOGDIR/meta.txt"
head -20 "$LOGDIR/live_json.log" | tee -a "$LOGDIR/meta.txt"

echo "== try syslog live --userspace 12s ==" | tee -a "$LOGDIR/meta.txt"
pymobiledevice3 syslog live --udid "$UDID" --userspace >"$LOGDIR/live_userspace.log" 2>&1 &
PID=$!
sleep 12
kill "$PID" 2>/dev/null || true
wait "$PID" 2>/dev/null || true
wc -c "$LOGDIR/live_userspace.log" | tee -a "$LOGDIR/meta.txt"
head -40 "$LOGDIR/live_userspace.log" | tee -a "$LOGDIR/meta.txt"

echo "LOGDIR=$LOGDIR"
