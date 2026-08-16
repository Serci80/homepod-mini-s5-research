#!/usr/bin/env bash
# dfu_pid_watch.sh — high-res watch for Apple DFU PID 0x1227 (dec 4647)
# Usage: ./tools/dfu_pid_watch.sh [seconds] [interval_ms]
set -euo pipefail
PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:${PATH:-}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SECS="${1:-180}"
IMS="${2:-50}"
TS="$(date +%Y%m%d_%H%M%S)"
OUT="$ROOT/evidence/runs/${TS}_dfu_pid_watch"
mkdir -p "$OUT"
echo "start_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ) secs=$SECS interval_ms=$IMS" | tee "$OUT/meta.txt"
echo "utc,epoch_ms,usb_pid,product_name" >"$OUT/poll.csv"
END=$(( $(date +%s) + SECS ))
seen_1227=0
prev=""
while [[ $(date +%s) -lt $END ]]; do
  ms=$(( $(date +%s) * 1000 ))
  utc="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  ioreg_out="$(ioreg -r -c IOUSBHostDevice -l -w0 2>/dev/null || true)"
  # Prefer HomePod / Apple Mobile Device / DFU strings
  pid_dec="$(echo "$ioreg_out" | rg -m1 'idProduct"?\s*=\s*([0-9]+)' -or '$1' || true)"
  # Multiple devices: scan all idProduct near Apple
  all_pids="$(echo "$ioreg_out" | rg '"idProduct" = ([0-9]+)' -or '$1' || true)"
  pname="$(echo "$ioreg_out" | rg -m1 '"USB Product Name" = "([^"]+)"' -or '$1' || echo na)"
  for pid_dec in $all_pids none; do
    case "$pid_dec" in
      4784) p=0x12B0 ;;
      4737) p=0x1281 ;;
      4647) p=0x1227; seen_1227=1 ;;
      4780) p=0x12AC ;;
      none|"") p=none ;;
      *) p="dec:$pid_dec" ;;
    esac
    echo "$utc,$ms,$p,$pname" >>"$OUT/poll.csv"
    if [[ "$p" == "0x1227" && "$prev" != "0x1227" ]]; then
      echo "DFU_SEEN $utc" | tee -a "$OUT/DFU_HITS.txt"
      echo "$ioreg_out" >"$OUT/ioreg_at_dfu.txt"
    fi
    prev="$p"
  done
  python3 -c "import time; time.sleep(${IMS}/1000.0)"
done
echo "seen_1227=$seen_1227 end_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)" | tee -a "$OUT/meta.txt"
cut -d, -f3 "$OUT/poll.csv" | sort | uniq -c | tee "$OUT/pid_counts.txt"
echo "OUT=$OUT"
