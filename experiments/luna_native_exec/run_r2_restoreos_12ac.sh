#!/usr/bin/env bash
# R2 — RestoreOS 0x12AC erreichen, STOP vor ASR/Ramrod (attempt3), lesende Probe.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
STAMP=$(date -u +%Y%m%d_%H%M%S)
OUT="$ROOT/experiments/luna_native_exec/first_code_runs/r2_restoreos_${STAMP}"
mkdir -p "$OUT"
export PATH="/opt/homebrew/bin:/Users/serci/Library/Python/3.9/bin:${PATH:-}"
ECID="${HOMEPOD_ECID:-0x001c83020c03402e}"
if [[ -f "/Users/serci/Library/Group Containers/K36BKF7T3D.group.com.apple.configurator/Library/Caches/Firmware/AudioAccessory5,1_27.2.1_24K157_Restore.ipsw" ]]; then
  export T8006_IPSW="/Users/serci/Library/Group Containers/K36BKF7T3D.group.com.apple.configurator/Library/Caches/Firmware/AudioAccessory5,1_27.2.1_24K157_Restore.ipsw"
elif [[ -f "/Users/serci/Documents/Projects/HomePod/04_FIRMWARE_RESTORE/IPSW/Library_iTunes/AudioAccessory5,1_27.2.1_24K157_Restore.ipsw" ]]; then
  export T8006_IPSW="/Users/serci/Documents/Projects/HomePod/04_FIRMWARE_RESTORE/IPSW/Library_iTunes/AudioAccessory5,1_27.2.1_24K157_Restore.ipsw"
else
  echo "MISSING_IPSW" | tee "$OUT/VERDICT.txt"
  exit 2
fi
export HOMEPOD_ECID="$ECID" T8006_RESTORE_BOOT_OUT="$OUT/restore_boot"
export LUNA_SKIP_IRECOVERY_TAIL=0 T8006_HANDOFF_IRECOVERY=1 T8006_SKIP_IBEC_REFRESH=0

{
  echo "# R2 user approved 2026-11-26"
  echo "boot_args=nand-enable-reformat in TSS identity (Erase); script stops USB watch at 0x12AC"
} >"$OUT/R2_CONSENT.md"

"$ROOT/scripts/luna_s5/luna_usb_quiesce_vm.sh" | tee "$OUT/vm_quiesce.txt" || true

python3 "$ROOT/experiments/luna_native_exec/recovery_controlled_test.py" \
  --out "$OUT/enter_only.json" \
  --i-consent-enter-recovery 2>&1 | tee "$OUT/enter_recovery_log.txt" || true

sleep 12
irecovery -q | tee "$OUT/pre_attempt3_irecovery.txt" || true

python3 "$ROOT/scripts/homepod_recovery_tools/t8006_restoreos_boot_001_attempt3.py" \
  2>"$OUT/attempt3_stderr.txt" | tee "$OUT/attempt3_stdout.txt"
ATTEMPT_RC=${PIPESTATUS[0]}

python3 "$ROOT/experiments/luna_native_exec/restoreos_12ac_readonly_probe.py" \
  --out "$OUT/restoreos_12ac_probe.json" 2>&1 | tee "$OUT/probe_stdout.txt"

{
  echo "attempt3_rc=$ATTEMPT_RC"
  if [[ -f "$OUT/restore_boot/report_summary.json" ]]; then cat "$OUT/restore_boot/report_summary.json"; fi
} >"$OUT/VERDICT.txt"

echo "artifacts=$OUT"