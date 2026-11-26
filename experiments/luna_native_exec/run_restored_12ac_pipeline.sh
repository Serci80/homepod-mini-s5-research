#!/usr/bin/env bash
# Recovery/1281 → 0x12AC (attempt3 stop) → mobile.restored QueryValue probe.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
STAMP=$(date -u +%Y%m%d_%H%M%S)
OUT="$ROOT/experiments/luna_native_exec/first_code_runs/restored_probe_${STAMP}"
mkdir -p "$OUT"
export PATH="/opt/homebrew/bin:/Users/serci/Library/Python/3.9/bin:${PATH:-}"
ECID="${HOMEPOD_ECID:-0x001c83020c03402e}"
export HOMEPOD_ECID="$ECID"

gate() { python3 "$ROOT/scripts/homepod_recovery_tools/homepod_dfu_gate_check.py" 2>/dev/null || true; }
PID=$(gate | sed -n 's/.*PID=\(0x[0-9A-Fa-f]*\).*/\1/p' | head -1)
echo "gate_pid=$PID" | tee "$OUT/mode.txt"

PID_LC=$(echo "$PID" | tr '[:upper:]' '[:lower:]')
if [[ "$PID_LC" != "0x12ac" ]] && [[ "$PID_LC" == "0x12b0" ]]; then
  python3 "$ROOT/experiments/luna_native_exec/recovery_controlled_test.py" \
    --out "$OUT/enter.json" --i-consent-enter-recovery 2>&1 | tee "$OUT/enter_log.txt"
  sleep 10
  PID=$(gate | sed -n 's/.*PID=\(0x[0-9A-Fa-f]*\).*/\1/p' | head -1)
fi

if [[ "$PID_LC" != "0x12ac" ]] && [[ "$PID_LC" == "0x1281" ]]; then
  export T8006_IPSW="${T8006_IPSW:-/Users/serci/Library/Group Containers/K36BKF7T3D.group.com.apple.configurator/Library/Caches/Firmware/AudioAccessory5,1_27.2.1_24K157_Restore.ipsw}"
  export T8006_RESTORE_BOOT_OUT="$OUT/restore_boot" LUNA_SKIP_IRECOVERY_TAIL=0 T8006_HANDOFF_IRECOVERY=1
  python3 "$ROOT/scripts/homepod_recovery_tools/t8006_restoreos_boot_001_attempt3.py" \
    2>"$OUT/attempt3_err.txt" | tee "$OUT/attempt3_out.txt"
  for _ in $(seq 1 40); do
    gate | rg -qi '0x12ac' && break
    sleep 1
  done
  sleep 5
fi

cd "$ROOT/experiments/luna_native_exec"
TICKET="$OUT/restore_boot/ApImg4Ticket.der"
python3 restored_data_request_mapper.py \
  --out "$OUT/restored_data_request_mapper.json" --ecid "$ECID" \
  --ticket "${TICKET}" --max-messages 300 --wait-s 10 \
  --allow-destructive-types 2>&1 | tee "$OUT/probe_log.txt" || true

python3 mobile_restored_readonly_probe.py \
  --out "$OUT/mobile_restored_probe.json" --ecid "$ECID" 2>&1 | tee -a "$OUT/probe_log.txt" || true

python3 usb_transfer_correlator.py \
  --attempt3-report "$OUT/restore_boot/report_summary.json" \
  --mapper-report "$OUT/restored_data_request_mapper.json" \
  --out "$OUT/usb_transfer_correlation.json" 2>&1 | tee -a "$OUT/probe_log.txt" || true

python3 "$ROOT/experiments/luna_native_exec/restoreos_12ac_readonly_probe.py" \
  --out "$OUT/usb_surface.json" 2>&1 | tee -a "$OUT/probe_log.txt" || true

echo "artifacts=$OUT"