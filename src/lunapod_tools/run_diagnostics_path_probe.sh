#!/bin/bash
# run_diagnostics_path_probe.sh — CoreDevice/devicectl paths to DiagnosticsService (read-only)
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="$ROOT/logs/phase2/diagnostics_path_$STAMP"
DEVICE="${DEVICE:-<REDACTED_NAME>}"
BUNDLE="com.apple.DiagnosticsService"
mkdir -p "$LOGDIR"

run_cmd() {
  local label="$1"
  shift
  echo "CMD_BEGIN	$label"
  echo "CMD_LINE	$*"
  "$@" >"$LOGDIR/${label}.stdout.txt" 2>"$LOGDIR/${label}.stderr.txt"
  local ec=$?
  echo "CMD_EXIT	$label	$ec"
  head -c 400 "$LOGDIR/${label}.stderr.txt" 2>/dev/null | tr '\n' ' '
  echo
  return 0
}

{
  echo "PROBE_START	diagnostics_path_probe"
  echo "device	$DEVICE"
  echo "bundle	$BUNDLE"
  echo "ts_utc	$(date -u +%Y-%m-%dT%H:%M:%SZ)"
} | tee "$LOGDIR/summary.txt"

run_cmd devicectl_apps \
  xcrun devicectl device info apps --device "$DEVICE" \
  --include-all-apps --bundle-id "$BUNDLE" \
  --columns '*' --json-output "$LOGDIR/devicectl_apps.json"

run_cmd devicectl_processes_diag \
  xcrun devicectl device info processes --device "$DEVICE" \
  --filter "executableName CONTAINS 'Diag' OR bundleIdentifier CONTAINS 'Diag'" \
  --columns '*' --json-output "$LOGDIR/devicectl_processes_diag.json"

run_cmd devicectl_files_container \
  xcrun devicectl device info files --device "$DEVICE" \
  --domain-type appDataContainer --domain-identifier "$BUNDLE" \
  --columns '*' --json-output "$LOGDIR/devicectl_files_container.json"

run_cmd devicectl_files_crashlogs \
  xcrun devicectl device info files --device "$DEVICE" \
  --domain-type systemCrashLogs \
  --columns '*' --json-output "$LOGDIR/devicectl_files_crashlogs.json"

run_cmd devicectl_sysdiagnose_dryrun \
  xcrun devicectl device sysdiagnose --device "$DEVICE" \
  --dry-run-only --timeout 90 \
  --json-output "$LOGDIR/devicectl_sysdiagnose_dryrun.json"

run_cmd devicectl_notification_observe \
  xcrun devicectl device notification observe --device "$DEVICE" \
  --name com.apple.mobile.lockdown.host_attached \
  --name com.apple.mobile.lockdown.developer_mode_status \
  --session-timeout 20 --timeout 30 \
  --json-output "$LOGDIR/devicectl_notification_observe.json"

python3 - "$LOGDIR" <<'PY'
import json, sys
from pathlib import Path
logdir = Path(sys.argv[1])
for name in ["devicectl_apps", "devicectl_processes_diag", "devicectl_files_container",
             "devicectl_files_crashlogs", "devicectl_sysdiagnose_dryrun"]:
    jp = logdir / f"{name}.json"
    if not jp.exists():
        print(f"json_missing\t{name}")
        continue
    try:
        data = json.loads(jp.read_text())
        err = data.get("error") or data.get("errors")
        if err:
            print(f"json_error\t{name}\t{err}")
        else:
            print(f"json_ok\t{name}")
    except Exception as e:
        print(f"json_parse_fail\t{name}\t{e}")
PY

echo "PROBE_END	rc=0" | tee -a "$LOGDIR/summary.txt"
echo "Logs: $LOGDIR"
