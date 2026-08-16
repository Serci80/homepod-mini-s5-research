#!/usr/bin/env bash
# HOMEPOD-DFUUSB-002 — observational USB PID / Apple-device monitor
# Usage: ./scripts/usb_pid_monitor_dfuusb002.sh [interval_sec] [duration_sec]
# Does not send VDM or touch the device.

set -euo pipefail
INTERVAL="${1:-1}"
DURATION="${2:-120}"
OUT_DIR="${OUT_DIR:-/Users/<USER>/Desktop/HomePod_Recovery_Research/artifacts/dfuusb_002}"
mkdir -p "$OUT_DIR"
STAMP=$(date +%Y%m%d_%H%M%S)
LOG="$OUT_DIR/usb_monitor_${STAMP}.csv"
SNAP="$OUT_DIR/usb_monitor_${STAMP}_snapshots.txt"

echo "interval=${INTERVAL}s duration=${DURATION}s log=$LOG"
echo "timestamp,epoch,pid_hex,product_name,vid,note" > "$LOG"
echo "=== USB monitor start $(date -Iseconds) ===" | tee "$SNAP"

END=$((SECONDS + DURATION))
PREV=""

while (( SECONDS < END )); do
  TS=$(date -Iseconds)
  EPOCH=$(date +%s)
  # Parse Apple (0x05AC / 1452) USB host devices from ioreg
  BLOCK=$(ioreg -p IOUSB -l -w0 2>/dev/null || true)
  FOUND=0
  while IFS= read -r line; do
    :
  done <<< ""

  python3 - "$TS" "$EPOCH" "$LOG" <<'PY' || true
import re, sys, time
ts, epoch, logpath = sys.argv[1], sys.argv[2], sys.argv[3]
import subprocess
try:
    text = subprocess.check_output(["ioreg", "-p", "IOUSB", "-l", "-w0"], text=True, stderr=subprocess.DEVNULL)
except Exception as e:
    open(logpath, "a").write(f"{ts},{epoch},,,ioreg_failed\n")
    sys.exit(0)

# Also note absence
blocks = re.split(r"\+-o ", text)
rows = []
for b in blocks[1:]:
    name = b.split("\n", 1)[0].strip()
    vid_m = re.search(r'"idVendor"\s*=\s*(\d+)', b)
    pid_m = re.search(r'"idProduct"\s*=\s*(\d+)', b)
    prod_m = re.search(r'"USB Product Name"\s*=\s*"([^"]*)"', b)
    if not vid_m or not pid_m:
        continue
    vid = int(vid_m.group(1))
    pid = int(pid_m.group(1))
    if vid != 1452:  # Apple
        continue
    prod = prod_m.group(1) if prod_m else name.split("<", 1)[0].strip()
    note = ""
    if pid == 0x1227:
        note = "SecureROM_DFU"
    elif pid == 0x1281:
        note = "Recovery"
    elif pid == 0x12AC:
        note = "RestoreOS"
    elif pid == 0x12B0:
        note = "BootedOS"
    else:
        note = "Apple_USB_other"
    rows.append((pid, prod, vid, note))

with open(logpath, "a") as f:
    if not rows:
        f.write(f"{ts},{epoch},NONE,,1452,no_Apple_IOUSBHostDevice\n")
    for pid, prod, vid, note in rows:
        f.write(f"{ts},{epoch},0x{pid:04x},{prod},{vid},{note}\n")
        print(f"{ts}  PID=0x{pid:04x}  {prod}  [{note}]")
PY

  # Highlight watchlist in snapshot every tick
  {
    echo "---- $TS ----"
    echo "$BLOCK" | grep -E 'idProduct|USB Product Name|idVendor|HomePod|Recovery|DFU' | head -40 || true
  } >> "$SNAP"

  sleep "$INTERVAL"
done

echo "=== USB monitor end $(date -Iseconds) ===" | tee -a "$SNAP"
echo "Wrote $LOG"
