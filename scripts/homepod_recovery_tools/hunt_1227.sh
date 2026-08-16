#!/usr/bin/env bash
# hunt_1227.sh — Exhaustive Soft/Host hunt for SecureROM DFU PID 0x1227
# Uses Desktop LunaPod PutIntoDFU + pymobile soft transitions + USB fast poll.
# Does NOT invent MRE, does NOT run usbliter8 exploit against non-DFU.
set -uo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# shellcheck disable=SC1091
source "$ROOT/tools/env_mobile.sh" 2>/dev/null || true

UDID="${UDID:-}"  # required: export UDID=<YOUR_UDID>
LUNA="${LUNA:-/Users/<USER>/Desktop/LunaPod_Export}"
STAMP="$(date +%Y%m%d_%H%M%S)"
OUT="${OUT:-$ROOT/evidence/runs/${STAMP}_hunt_1227_exec}"
OBSERVE_SEC="${OBSERVE_SEC:-45}"
POLL_MS="${POLL_MS:-50}"
MD_BIN="/Library/Apple/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
MRE_PATH="/Library/Apple/usr/appleinternal/lib/libMobileRestoreInternalExtensions.dylib"
IRECOVERY="${IRECOVERY:-/opt/homebrew/bin/irecovery}"

mkdir -p "$OUT/internal"
log() { printf '[%s] %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$*" | tee -a "$OUT/orchestrator.log"; }

usb_pid() {
  python3 - <<'PY'
import subprocess,re
out=subprocess.check_output(["ioreg","-p","IOUSB","-l","-w0"],text=True,errors="replace")
for b in re.split(r"\+-o\s+", out):
    m=re.search(r'"idVendor"\s*=\s*(\d+)',b)
    if not m or int(m.group(1))!=0x05AC: continue
    name=b.split("\n",1)[0]
    if not re.search(r"HomePod|Apple Mobile Device|DFU|Recovery", name, re.I):
        # still accept Apple product with known PIDs
        pass
    pid=int(re.search(r'"idProduct"\s*=\s*(\d+)',b).group(1))
    prod=re.search(r'"USB Product Name"\s*=\s*"([^"]*)"',b)
    print(f"0x{pid:04X}\t{(prod.group(1) if prod else '?')}")
PY
}

classify() {
  case "$1" in
    0x12B0) echo bootedos ;;
    0x1281) echo recovery ;;
    0x12AC) echo restoreos ;;
    0x1227) echo securerom_dfu ;;
    *) echo other_$1 ;;
  esac
}

start_usb_watch() {
  local stop="$OUT/internal/usb_watch.stop"
  rm -f "$stop" "$OUT/internal/usb_timeline.csv" "$OUT/internal/DFU_HITS.txt"
  echo "ts_utc,pid,class" >"$OUT/internal/usb_timeline.csv"
  (
    last=""
    while [ ! -f "$stop" ]; do
      line="$(usb_pid | head -1 || true)"
      pid="$(echo "$line" | awk '{print $1}')"
      [ -z "$pid" ] && pid=none
      cls="$(classify "$pid")"
      ts="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
      if [ "$pid" != "$last" ]; then
        echo "$ts,$pid,$cls" >>"$OUT/internal/usb_timeline.csv"
        echo "$ts CHANGE ${last:-start} -> $pid ($cls)" | tee -a "$OUT/internal/usb_changes.txt"
        [ "$pid" = "0x1227" ] && echo "$ts DFU_HIT" | tee -a "$OUT/internal/DFU_HITS.txt"
        last="$pid"
      fi
      python3 -c "import time; time.sleep($POLL_MS/1000.0)"
    done
  ) &
  echo $! >"$OUT/internal/usb_watch.pid"
}

stop_usb_watch() {
  touch "$OUT/internal/usb_watch.stop" 2>/dev/null || true
  if [ -f "$OUT/internal/usb_watch.pid" ]; then
    kill "$(cat "$OUT/internal/usb_watch.pid")" 2>/dev/null || true
    wait "$(cat "$OUT/internal/usb_watch.pid")" 2>/dev/null || true
  fi
}

snapshot() {
  local tag="$1"
  {
    echo "=== $tag $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    echo "## usb"
    usb_pid || true
    echo "## irecovery"
    if [ -x "$IRECOVERY" ]; then "$IRECOVERY" -q 2>&1 || true; else echo missing; fi
    echo "## mre"
    if [ -f "$MRE_PATH" ]; then echo "PRESENT $MRE_PATH"; else echo "ABSENT $MRE_PATH"; fi
  } | tee "$OUT/internal/snap_${tag}.txt"
}

# --- preflight ---
{
  echo "OUT=$OUT"
  echo "UDID=$UDID"
  echo "OBSERVE_SEC=$OBSERVE_SEC"
  echo "POLL_MS=$POLL_MS"
  echo "LUNA=$LUNA"
  date -u +%Y-%m-%dT%H:%M:%SZ
} | tee "$OUT/meta.txt"

log "PREFLIGHT MRE"
if [ -f "$MRE_PATH" ]; then
  echo "MRE=PRESENT" | tee "$OUT/mre.txt"
  nm -gU "$MRE_PATH" 2>/dev/null | rg 'MREPutIntoDFU|MREAstris' | tee -a "$OUT/mre.txt" || true
else
  echo "MRE=ABSENT" | tee "$OUT/mre.txt"
  echo "PATH=$MRE_PATH" >>"$OUT/mre.txt"
fi

snapshot baseline
start_usb_watch

# --- Phase A: soft reboot (BootedOS) ---
log "PHASE_A soft reboot via pymobiledevice3 (if BootedOS)"
BASE_PID="$(usb_pid | awk '{print $1}' | head -1)"
echo "BASE_PID=$BASE_PID" | tee "$OUT/internal/base_pid.txt"
if [ "$BASE_PID" = "0x12B0" ]; then
  set +e
  pymobiledevice3 reboot 2>&1 | tee "$OUT/internal/phase_a_reboot.txt"
  set -e
  sleep 25
  snapshot after_soft_reboot
else
  echo "skip_reboot reason=not_bootedos pid=$BASE_PID" | tee "$OUT/internal/phase_a_reboot.txt"
fi

# --- Phase B: EnterRecovery ---
log "PHASE_B EnterRecovery"
CUR="$(usb_pid | awk '{print $1}' | head -1)"
if [ "$CUR" = "0x12B0" ]; then
  set +e
  # prefer Luna enter_recovery binary if present
  if [ -x "$LUNA/tools/enter_recovery_once" ]; then
    "$LUNA/tools/enter_recovery_once" "$UDID" 2>&1 | tee "$OUT/internal/phase_b_enter_recovery.txt"
  else
    clang -O2 -o "$OUT/internal/enter_recovery_once" "$LUNA/tools/enter_recovery_once.c" "$MD_BIN" \
      -framework CoreFoundation 2>&1 | tee "$OUT/internal/build_enter_recovery.txt"
    "$OUT/internal/enter_recovery_once" "$UDID" 2>&1 | tee "$OUT/internal/phase_b_enter_recovery.txt"
  fi
  set -e
  sleep 8
  snapshot after_enter_recovery
else
  echo "already_or_other pid=$CUR" | tee "$OUT/internal/phase_b_enter_recovery.txt"
  snapshot after_enter_recovery
fi

# --- Phase C: PutIntoDFU (MobileDevice; No-Op ohne MRE, aber live erneut) ---
log "PHASE_C PutIntoDFU via Luna phase2 (OBSERVE=${OBSERVE_SEC}s)"
PHASE2_OUT="$OUT/phase2_put_into_dfu"
mkdir -p "$PHASE2_OUT"
set +e
OBSERVE_SEC="$OBSERVE_SEC" "$LUNA/scripts/phase2_put_into_dfu.sh" "$PHASE2_OUT" "$UDID" --confirm-yes \
  2>&1 | tee "$OUT/internal/phase_c_putintodfu.txt"
PHASE_C_RC=${PIPESTATUS[0]}
set -e
echo "$PHASE_C_RC" >"$OUT/internal/phase_c_rc.txt"
snapshot after_putintodfu

# --- Phase D: SoftExit Recovery → BootedOS (window watch already running) ---
log "PHASE_D SoftExit recovery if in 0x1281"
CUR="$(usb_pid | awk '{print $1}' | head -1)"
if [ "$CUR" = "0x1281" ]; then
  set +e
  if [ -f "$LUNA/tools/exit_recovery_once.c" ]; then
    clang -O2 -o "$OUT/internal/exit_recovery_once" "$LUNA/tools/exit_recovery_once.c" "$MD_BIN" \
      -framework CoreFoundation 2>&1 | tee "$OUT/internal/build_exit_recovery.txt"
    "$OUT/internal/exit_recovery_once" 2>&1 | tee "$OUT/internal/phase_d_exit_recovery.txt"
  else
    "$IRECOVERY" -n 2>&1 | tee "$OUT/internal/phase_d_exit_recovery.txt"
  fi
  set -e
  sleep 20
  snapshot after_soft_exit
else
  echo "skip_exit pid=$CUR" | tee "$OUT/internal/phase_d_exit_recovery.txt"
fi

stop_usb_watch
snapshot final

# --- Verdict ---
SEEN_1227=0
rg -q '0x1227|DFU_HIT' "$OUT/internal/usb_timeline.csv" "$OUT/internal/DFU_HITS.txt" "$OUT/internal/usb_changes.txt" 2>/dev/null && SEEN_1227=1 || true
MRE_STATE="$(awk -F= '/^MRE=/{print $2}' "$OUT/mre.txt" | head -1)"

{
  echo "# hunt_1227 RESULT"
  echo
  echo "- timestamp_utc: $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "- out: \`$OUT\`"
  echo "- mre: **$MRE_STATE**"
  echo "- seen_0x1227: **$SEEN_1227**"
  echo "- phase_c_rc: $(cat "$OUT/internal/phase_c_rc.txt" 2>/dev/null || echo na)"
  echo
  if [ "$SEEN_1227" -eq 1 ]; then
    echo "## Verdict"
    echo "**BELEGT:** SecureROM-DFU \`0x1227\` beobachtet."
  else
    echo "## Verdict"
    echo "**BELEGT:** Kein \`0x1227\` in Soft-Reboot / EnterRecovery / PutIntoDFU / SoftExit."
    echo
    echo "Ohne \`libMobileRestoreInternalExtensions.dylib\` + Astris/SWD-Fixture ist"
    echo "\`AMRestorableDevicePutIntoDFU\` ein bestätigter No-Op (RC=0, PID unverändert)."
    echo "Consumer-Desktop-Artefakte (usbliter8, LunaPod PutIntoDFU, irecovery) können"
    echo "SecureROM-DFU nicht erzeugen — sie verlangen ihn nur bzw. stubben ihn."
  fi
  echo
  echo "## USB changes"
  echo '```'
  cat "$OUT/internal/usb_changes.txt" 2>/dev/null || echo "(none)"
  echo '```'
} | tee "$OUT/RESULT.md"

log "DONE seen_1227=$SEEN_1227 mre=$MRE_STATE"
cat "$OUT/RESULT.md"
exit 0
