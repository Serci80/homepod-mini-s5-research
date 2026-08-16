#!/usr/bin/env bash
# usb_fast_poll.sh — side hardener for Recovery PID 0x1281 visibility
# Usage: ./tools/usb_fast_poll.sh <outdir> [seconds] [interval_ms]
set -euo pipefail
PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:${PATH:-}"
OUT="${1:?outdir}"
SECS="${2:-120}"
IMS="${3:-200}"
mkdir -p "$OUT"
END=$(( $(date +%s) + SECS ))
echo "start_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ) secs=$SECS interval_ms=$IMS" | tee "$OUT/meta.txt"
echo "utc,epoch_ms,usb_pid,sink" >"$OUT/poll.csv"
seen_1281=0
while [[ $(date +%s) -lt $END ]]; do
  ms=$(( $(date +%s) * 1000 ))
  utc="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  ioreg_out="$(ioreg -r -n HomePod -l -w0 2>/dev/null || true)"
  pid_dec="$(echo "$ioreg_out" | rg -m1 '"idProduct" = ([0-9]+)' -or '$1' || true)"
  sink="$(echo "$ioreg_out" | rg -m1 '"UsbPowerSinkAllocation" = ([0-9]+)' -or '$1' || echo na)"
  case "$pid_dec" in
    4784) p=0x12B0 ;;
    4737) p=0x1281; seen_1281=1 ;;
    4647) p=0x1227 ;;
    "") p=none ;;
    *) p="dec:$pid_dec" ;;
  esac
  echo "$utc,$ms,$p,$sink" >>"$OUT/poll.csv"
  # also sample irecovery if binary present and in recovery-ish state
  if [[ "$p" == "0x1281" || "$p" == "none" ]] && command -v irecovery >/dev/null 2>&1; then
    irecovery -q >"$OUT/irecovery_${ms}.txt" 2>&1 || true
  fi
  python3 - <<PY
import time; time.sleep(${IMS}/1000.0)
PY
done
echo "seen_1281=$seen_1281 end_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)" | tee -a "$OUT/meta.txt"
# summarize unique pids
cut -d, -f3 "$OUT/poll.csv" | sort | uniq -c | tee "$OUT/pid_counts.txt"
