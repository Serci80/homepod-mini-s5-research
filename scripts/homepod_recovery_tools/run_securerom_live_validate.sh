#!/bin/zsh
# Live-Validierung SecureROM-Synthese am HomePod mini.
# Kein PutIntoDFU, kein Finder-Restore, kein EnterRecovery-Repeat.
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/env_mobile.sh
export PYTHONWARNINGS=ignore
export PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:$PATH"

UDID="${UDID:-}"  # required: export UDID=<YOUR_UDID>
SECS_WATCH="${SECS_WATCH:-90}"
IMS="${IMS:-50}"
TS="$(date +%Y%m%d_%H%M%S)"
OUT="evidence/runs/${TS}_securerom_live"
mkdir -p "$OUT"/{baseline,mfg,watch_reboot,watch_dwell}

log() { echo "[$(date -u +%H:%M:%SZ)] $*" | tee -a "$OUT/meta.txt"; }

pid_label() {
  case "$1" in
    4784) echo 0x12B0 ;;
    4737) echo 0x1281 ;;
    4647) echo 0x1227 ;;
    4780) echo 0x12AC ;;
    61460) echo 0xF014 ;;
    61461) echo 0xF015 ;;
    ""|none) echo none ;;
    *) echo "dec:$1" ;;
  esac
}

# --- A) Baseline USB ---
log "A baseline USB"
{
  echo "utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  system_profiler SPUSBDataType 2>/dev/null | rg -A8 -i 'HomePod|Apple Mobile Device|DFU|0x1227|0xf014' || true
  echo "--- ioreg Apple USB idProduct ---"
  ioreg -p IOUSB -l -w0 2>/dev/null | rg -i 'idVendor|idProduct|USB Product Name|USB Vendor Name|BCD|HomePod|DFU|Port DFU' || true
} | tee "$OUT/baseline/usb.txt"

# Collect all Apple (0x05AC=1452) idProducts
python3 - <<'PY' | tee "$OUT/baseline/apple_pids.txt"
import subprocess, re
out = subprocess.check_output(["ioreg","-p","IOUSB","-l","-w0"], text=True, errors="replace")
blocks = re.split(r"\+-o ", out)
apple=[]
for b in blocks:
    vm = re.search(r'"idVendor" = (\d+)', b)
    if not vm or int(vm.group(1)) != 1452:  # 0x05AC
        continue
    m = re.search(r'"idProduct" = (\d+)', b)
    n = re.search(r'"USB Product Name" = "([^"]*)"', b)
    if m:
        pid=int(m.group(1))
        name=n.group(1) if n else "?"
        apple.append((f"0x{pid:04X}", pid, name))
print("apple_usb_devices", len(apple))
for hx,pid,name in apple:
    print(f"{hx}\t{pid}\t{name}")
print("has_1227", any(p==0x1227 for _,p,_ in apple))
print("has_F014", any(p==0xF014 for _,p,_ in apple))
print("has_12B0", any(p==0x12B0 for _,p,_ in apple))
print("has_1281", any(p==0x1281 for _,p,_ in apple))
PY

# --- B) Manufacturing path inventory ---
log "B MRE/SWD/Astris inventory"
{
  echo "=== MRE dylib ==="
  ls -la /Library/Apple/usr/appleinternal/lib/libMobileRestoreInternalExtensions.dylib 2>&1 || echo "MRE_DYLIB=absent"
  echo "=== ioreg SWD / Astris / Gorilla / Kong / HIDBridge ==="
  ioreg -l -w0 2>/dev/null | rg -i 'SWD|Astris|Gorilla|KongSWD|HIDBridge|PSDProbe|Kanzi|Poodle|Parrot|Koba|Chimp' || echo "(no matches)"
  echo "=== /dev serial-ish ==="
  ls /dev/cu.* /dev/tty.* 2>/dev/null | rg -i 'usb|serial|<REDACTED_DEVICE_ID>|swd|astris' || echo "(no matching cu/tty)"
  echo "=== pymobiledevice3 usbmux ==="
  pymobiledevice3 usbmux list 2>&1 || true
} | tee "$OUT/mfg/inventory.txt"

# --- C) Soft reboot + DFU/PortDFU watch ---
# Darwin reboot passes SecureROM without EnterRecovery API — neuer Hebel vs H-DFU-4 Soft.
log "C soft-reboot + ${SECS_WATCH}s watch @ ${IMS}ms (0x1227/0xF014/0x12xx)"

poll_loop() {
  local dest="$1" secs="$2"
  echo "utc,epoch_ms,usb_pid,product_name" >"$dest/poll.csv"
  local end=$(( $(date +%s) + secs ))
  local seen_1227=0 seen_f014=0
  while [[ $(date +%s) -lt $end ]]; do
    local ms=$(( $(date +%s) * 1000 ))
    local utc; utc="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    local ioreg_out; ioreg_out="$(ioreg -p IOUSB -l -w0 2>/dev/null || true)"
    local all_pids; all_pids="$(echo "$ioreg_out" | rg '"idProduct" = ([0-9]+)' -or '$1' || true)"
    local pname; pname="$(echo "$ioreg_out" | rg -m1 '"USB Product Name" = "([^"]+)"' -or '$1' || echo na)"
    [[ -z "$all_pids" ]] && all_pids="none"
    for pid_dec in $all_pids; do
      local p; p="$(pid_label "$pid_dec")"
      echo "$utc,$ms,$p,$pname" >>"$dest/poll.csv"
      if [[ "$p" == "0x1227" ]]; then
        seen_1227=1
        echo "DFU_SEEN $utc" | tee -a "$dest/DFU_HITS.txt"
        echo "$ioreg_out" >"$dest/ioreg_at_dfu.txt"
      fi
      if [[ "$p" == "0xF014" || "$p" == "0xF015" ]]; then
        seen_f014=1
        echo "PORTDFU_SEEN $utc $p" | tee -a "$dest/PORTDFU_HITS.txt"
      fi
    done
    python3 -c "import time; time.sleep(${IMS}/1000.0)"
  done
  echo "seen_1227=$seen_1227 seen_f014=$seen_f014 end_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)" | tee "$dest/meta.txt"
  cut -d, -f3 "$dest/poll.csv" | sort | uniq -c | tee "$dest/pid_counts.txt"
}

# start watch, then reboot
(
  poll_loop "$OUT/watch_reboot" "$SECS_WATCH"
) &
WPID=$!
sleep 2
log "issuing diagnostics restart (soft reboot)"
pymobiledevice3 diagnostics restart --udid "$UDID" 2>&1 | tee "$OUT/watch_reboot/restart.txt" || \
  pymobiledevice3 restart --udid "$UDID" 2>&1 | tee -a "$OUT/watch_reboot/restart.txt" || \
  echo "RESTART_CMD_FAILED" | tee -a "$OUT/watch_reboot/restart.txt"
wait $WPID || true

# --- D) short dwell after reboot (catch late enum) ---
log "D dwell 30s post-reboot"
poll_loop "$OUT/watch_dwell" 30

# --- Summary ---
python3 - <<PY | tee "$OUT/SUMMARY.md"
from pathlib import Path
out = Path("$OUT")
def counts(p):
    f = p/"pid_counts.txt"
    return f.read_text() if f.exists() else "(missing)"
print("# SecureROM live validation")
print()
print(f"OUT: {out}")
print()
print("## Baseline")
print("\`\`\`")
print((out/"baseline/apple_pids.txt").read_text())
print("\`\`\`")
print()
print("## MRE/SWD")
mfg=(out/"mfg/inventory.txt").read_text()
print("- MRE dylib absent:", "MRE_DYLIB=absent" in mfg or "No such file" in mfg)
print("- SWD/Astris ioreg hits:", "no matches" in mfg)
print()
print("## Soft-reboot watch")
print("\`\`\`")
print(counts(out/"watch_reboot"))
print("\`\`\`")
print()
print("## Post dwell")
print("\`\`\`")
print(counts(out/"watch_dwell"))
print("\`\`\`")
hits=[]
for name in ("watch_reboot/DFU_HITS.txt","watch_reboot/PORTDFU_HITS.txt","watch_dwell/DFU_HITS.txt","watch_dwell/PORTDFU_HITS.txt"):
    f=out/name
    if f.exists():
        hits.append(name+":\\n"+f.read_text())
print("## Hits")
print("\\n".join(hits) if hits else "(none)")
print()
print("## Verdict")
rb=(out/"watch_reboot/meta.txt").read_text() if (out/"watch_reboot/meta.txt").exists() else ""
dw=(out/"watch_dwell/meta.txt").read_text() if (out/"watch_dwell/meta.txt").exists() else ""
seen = "seen_1227=1" in rb+dw
port = "seen_f014=1" in rb+dw
if seen:
    print("POSITIV — 0x1227 während Soft-Reboot gesehen")
elif port:
    print("PortDFU gesehen (unerwartet am HomePod) — untersuchen")
else:
    print("NEGATIV — Soft-Reboot exponiert kein 0x1227/0xF014 (konsistent SecureROM-Synthese)")
PY

log "DONE OUT=$OUT"
echo "OUT=$OUT"
