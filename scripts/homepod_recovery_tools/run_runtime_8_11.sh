#!/usr/bin/env bash
# run_runtime_8_11.sh — Pflichtmatrix #8 #9 #10 #11 (nichtdestruktiv, Mac-USB erwartet)
# Usage: ./tools/run_runtime_8_11.sh
set -euo pipefail
PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:${PATH:-}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PROBE="$ROOT/tools/service_state_probe.sh"
UDID="${UDID:-}"  # required: export UDID=<YOUR_UDID>
TS="$(date +%Y%m%d_%H%M%S)"
RUN="$ROOT/evidence/runs/${TS}_runtime_8_11"
mkdir -p "$RUN"/{8_mux,9_coredevice,10_finder,11_ncm,logs}
echo "$RUN" >"$ROOT/evidence/runs/LATEST_RUNTIME_8_11.txt"
export MASTER_CSV="$RUN/service_timeline.csv"
echo "label,utc,usb_pid,sink,cd_state,ncm_ifaces,ncm_ioreg,airplay_browse,airplay_resolve,airplay_flags,raop_browse,raop_resolve,raop_sf,companion_resolve,companion_port,hap_resolve,hap_port,rtsp_ok" >"$MASTER_CSV"

log() { printf '[%s] %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$*" | tee -a "$RUN/logs/orchestrator.log"; }
probe() { bash "$PROBE" "$1" "$2"; }

{
  echo "# Runtime #8–#11"
  echo "start_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "udid=$UDID"
} | tee "$RUN/STATUS.md"

log "=== Baseline (Mac-USB expected) ==="
probe "$RUN/baseline" "00_baseline"

# --- #8 Mux / Lockdown idle vs active ---
log "=== #8 Mac communication idle vs active ==="
# Idle: only observe without hammering usbmux
sleep 5
probe "$RUN/8_mux/idle" "08_mux_idle"
# Active: burst lockdown/devicectl/usbmux traffic
mkdir -p "$RUN/8_mux/active_cmds"
set +e
for i in 1 2 3 4 5; do
  xcrun devicectl list devices >"$RUN/8_mux/active_cmds/devicectl_$i.txt" 2>&1
  # MobileDevice / remotectl
  /usr/libexec/remotectl list >"$RUN/8_mux/active_cmds/remotectl_$i.txt" 2>&1
  # optional ideviceinfo if present
  if command -v ideviceinfo >/dev/null 2>&1; then
    ideviceinfo -u "$UDID" >"$RUN/8_mux/active_cmds/idevice_$i.txt" 2>&1
  fi
done
set -e
probe "$RUN/8_mux/active" "08_mux_active"
{
  echo "#8 idle vs active"
  echo "idle:"; cat "$RUN/8_mux/idle/SUMMARY.txt"
  echo "active:"; cat "$RUN/8_mux/active/SUMMARY.txt"
} >"$RUN/8_mux/DIFF.txt"

# --- #9 CoreDevice tunnel connected vs kill attempt ---
log "=== #9 CoreDevice connected vs disrupt ==="
probe "$RUN/9_coredevice/connected" "09_cd_connected"
# Try to disrupt tunnel without unplugging USB (best-effort)
set +e
# Kill likely tunnel helpers if present (safe-ish: they restart)
pgrep -lf 'remotepairing|CoreDevice|devicectl' >"$RUN/9_coredevice/procs_before.txt" 2>&1
# Soft disrupt: list + open tunnel then leave; prefer NOT SIGKILL system daemons aggressively
xcrun devicectl device info details --device "$UDID" >"$RUN/9_coredevice/details_before.txt" 2>&1
# Attempt to close any RSD tunnels by restarting remoted is too invasive — instead
# document "physical-only window": briefly unload is not possible without SIP dance.
# Practical A/B: gather state when CD shows connected vs after forcing re-list / wait disconnect
# Wait and re-probe if state flips; also capture when CD says available while USB still present
for i in 1 2 3 4 5 6; do
  xcrun devicectl list devices 2>/dev/null | tee "$RUN/9_coredevice/list_$i.txt" | rg '<DEVICE_NAME>' || true
  sleep 5
done
probe "$RUN/9_coredevice/after_activity" "09_cd_after_activity"
# Physical-only proxy: if USB present but CD not connected — already captured in coldboot windows;
# here additionally capture NCM+USB with CD state token
{
  echo "#9"
  echo "connected:"; cat "$RUN/9_coredevice/connected/SUMMARY.txt"
  echo "after:"; cat "$RUN/9_coredevice/after_activity/SUMMARY.txt"
  echo "note=full 'tunnel kill' without unplug not safely automatable; compare CD tokens + prior USB-none windows"
} >"$RUN/9_coredevice/DIFF.txt"
set -e

# --- #10 Finder open vs closed ---
log "=== #10 Finder closed vs open ==="
# Ensure no Finder focus on device first
osascript -e 'tell application "Finder" to close every window' >/dev/null 2>&1 || true
sleep 3
probe "$RUN/10_finder/closed" "10_finder_closed"
open -a Finder
# Try to reveal device location vaguely — open computer window
osascript <<'APPLESCRIPT' >/dev/null 2>&1 || true
tell application "Finder"
  activate
  open home
end tell
APPLESCRIPT
sleep 8
probe "$RUN/10_finder/open" "10_finder_open"
{
  echo "#10"
  echo "closed:"; cat "$RUN/10_finder/closed/SUMMARY.txt"
  echo "open:"; cat "$RUN/10_finder/open/SUMMARY.txt"
} >"$RUN/10_finder/DIFF.txt"

# --- #11 NCM active vs unused ---
log "=== #11 NCM unused vs active traffic ==="
# Unused: ifaces up but no intentional traffic
probe "$RUN/11_ncm/unused" "11_ncm_unused"
# Active: ping6 to link-local on en12/en13 if present; try HTTP to known companion on NCM LL
mkdir -p "$RUN/11_ncm/traffic"
{
  echo "=== ifaces ==="
  ifconfig en12 2>&1 || true
  ifconfig en13 2>&1 || true
  echo "=== traffic burst ==="
  # Extract fe80 from en12/en13 and poke companion ports on known WiFi still for control;
  # Also try connecting to any fe80 discovered via airplay resolve on NCM scope — hard.
  # Practical: flood ICMP6 neighbor / UDP to NCM ifaces + multiple companion TCP reconnects
  for i in 1 2 3 4 5 6 7 8; do
    nc -z -G 1 <PRIVATE_IP> 49153 >/dev/null 2>&1 && echo "tcp49153_$i=ok" || echo "tcp49153_$i=fail"
    nc -z -G 1 <PRIVATE_IP> 7000 >/dev/null 2>&1 && echo "tcp7000_$i=ok" || echo "tcp7000_$i=fail"
  done
  # bytes on NCM
  netstat -I en12 -b 2>/dev/null || true
  netstat -I en13 -b 2>/dev/null || true
} | tee "$RUN/11_ncm/traffic/burst.txt"
probe "$RUN/11_ncm/active" "11_ncm_active"
{
  echo "#11"
  echo "unused:"; cat "$RUN/11_ncm/unused/SUMMARY.txt"
  echo "active:"; cat "$RUN/11_ncm/active/SUMMARY.txt"
} >"$RUN/11_ncm/DIFF.txt"

# Conclusion
python3 - <<'PY'
from pathlib import Path
run=Path("/Users/<USER>/Desktop/HomePod_Recovery_Research/evidence/runs")
# find latest via LATEST file
latest=(Path("/Users/<USER>/Desktop/HomePod_Recovery_Research/evidence/runs/LATEST_RUNTIME_8_11.txt")).read_text().strip()
r=Path(latest)
def sumry(p):
  f=r/p/"SUMMARY.txt"
  return f.read_text().strip() if f.exists() else "missing"
text=f"""
## Ergebnis #8–#11
### #8 mux idle
{sumry('8_mux/idle')}
### #8 mux active
{sumry('8_mux/active')}
### #9 CD connected
{sumry('9_coredevice/connected')}
### #9 CD after
{sumry('9_coredevice/after_activity')}
### #10 Finder closed
{sumry('10_finder/closed')}
### #10 Finder open
{sumry('10_finder/open')}
### #11 NCM unused
{sumry('11_ncm/unused')}
### #11 NCM active
{sumry('11_ncm/active')}
"""
open(r/"STATUS.md","a").write(text)
open(r/"CONCLUSION.md","w").write("# CONCLUSION #8–#11\n"+text+"""
## Labels
Compare rows in service_timeline.csv. If RTSP/Browse unchanged across A/B → BEWIESEN: factor not decisive for :7000 gate.
If unknown remains → design next measurement (do not stop).
""")
print(text)
PY

log "DONE $RUN"
echo "$RUN"
