#!/usr/bin/env bash
# run_decision_chain_probe.sh — high-res decision-chain sampler for RTSP :7000 gate
# Samples every INTERVAL seconds: USB pid/sink, NCM, CoreDevice, Lockdown HostAttached
# (if available), Browse/Resolve/flags, RTSP WiFi+NCM fe80, Companion ports.
# Optionally runs usb_fast_poll in parallel.
#
# Usage:
#   ./tools/run_decision_chain_probe.sh [duration_s] [interval_s]
# Env:
#   UDID, AIRPLAY_NAME, KNOWN_IPS, OUTDIR, USB_FAST=1|0, USB_FAST_MS
# Constraints: no Recovery/Restore; does not unplug.
# Requires full host access (USB/ioreg, dns-sd, lockdown MobileDevice); sandbox breaks NCM/mDNS.
set -euo pipefail
PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:${PATH:-}"

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DURATION="${1:-90}"
INTERVAL="${2:-2}"
UDID="${UDID:-}"  # required: export UDID=<YOUR_UDID>
AIRPLAY_NAME="${AIRPLAY_NAME:-<DEVICE_NAME>}"
RAOP_NAME="${RAOP_NAME:-E66BF76214D9@<DEVICE_NAME>}"
COMPANION_NAME="${COMPANION_NAME:-<DEVICE_NAME>}"
KNOWN_IPS="${KNOWN_IPS:-<PRIVATE_IP>}"
USB_FAST="${USB_FAST:-1}"
USB_FAST_MS="${USB_FAST_MS:-200}"
LUNAPOD="${LUNAPOD:-"/Users/<USER>/Desktop/LunaPod_Export}""

RUN_ID="$(date +%Y%m%d_%H%M%S)_decision_chain_probe"
OUTDIR="${OUTDIR:-$ROOT/evidence/runs/$RUN_ID}"
mkdir -p "$OUTDIR/samples" "$OUTDIR/lockdown" "$OUTDIR/usb_fast"
CSV="$OUTDIR/decision_chain_hires.csv"
echo "run=$OUTDIR duration_s=$DURATION interval_s=$INTERVAL udid=$UDID" | tee "$OUTDIR/meta.txt"

# header
echo "seq,utc,epoch_ms,usb_pid,sink,ncm_ifaces,ncm_ioreg,cd_state,host_attached,trusted_host,external_connected,airplay_browse,airplay_resolve,airplay_flags,raop_browse,raop_resolve,companion_resolve,companion_port,rtsp_wifi,rtsp_ncm_fe80,companion_ncm_open,notes" >"$CSV"

# optional parallel usb_fast_poll
USB_FAST_PID=""
if [[ "$USB_FAST" == "1" && -x "$ROOT/tools/usb_fast_poll.sh" ]]; then
  "$ROOT/tools/usb_fast_poll.sh" "$OUTDIR/usb_fast" "$DURATION" "$USB_FAST_MS" >"$OUTDIR/usb_fast/runner.log" 2>&1 &
  USB_FAST_PID=$!
  echo "usb_fast_poll pid=$USB_FAST_PID" | tee -a "$OUTDIR/meta.txt"
fi

# one-shot lockdown domain sample (battery + global keys) at start
DOMAINS_FILE="$OUTDIR/lockdown/domains.txt"
printf '%s\n' 'com.apple.mobile.battery' >"$DOMAINS_FILE"
if [[ -x "$LUNAPOD/tools/lockdown_domain_sweep" ]]; then
  set +e
  "$LUNAPOD/tools/lockdown_domain_sweep" \
    --outdir "$OUTDIR/lockdown" \
    --udid "$UDID" \
    --run-id dchain \
    --domains "$DOMAINS_FILE" \
    >"$OUTDIR/lockdown/sweep_start.txt" 2>&1
  set -e
  # extract host keys from any plist
  {
    echo "=== HostAttached keys (start) ==="
    find "$OUTDIR/lockdown" -name '*.plist' -print0 2>/dev/null \
      | xargs -0 -I{} plutil -p {} 2>/dev/null \
      | rg -i 'HostAttached|TrustedHost|ExternalConnected|UsbPower|BatteryCurrent|IsCharging|ExternalCharge' || true
  } | tee "$OUTDIR/lockdown/host_keys_start.txt"
else
  echo "lockdown_domain_sweep missing" | tee "$OUTDIR/lockdown/host_keys_start.txt"
fi

# ideviceinfo fallback
if command -v ideviceinfo >/dev/null 2>&1; then
  ideviceinfo -u "$UDID" 2>/dev/null | rg -i 'HostAttached|TrustedHost|ExternalConnected' \
    | tee "$OUTDIR/lockdown/ideviceinfo_host.txt" || true
fi

dns_brief() {
  local mode="$1" arg="$2" file="$3" secs="${4:-2}"
  set +e
  case "$mode" in
    B)
      ( dns-sd -B "$arg" local. >"$file" 2>&1 & local sp=$!; sleep "$secs"; kill $sp 2>/dev/null; wait $sp 2>/dev/null )
      ;;
    L)
      local name="$arg"; local type="$5"
      ( dns-sd -L "$name" "$type" local. >"$file" 2>&1 & local sp=$!; sleep "$secs"; kill $sp 2>/dev/null; wait $sp 2>/dev/null )
      ;;
  esac
  set -e
}

tcp_open() {
  local host="$1" port="$2"
  if nc -z -G 1 "$host" "$port" >/dev/null 2>&1; then echo 1; else echo 0; fi
}

rtsp_ok_host() {
  local host="$1"
  local resp
  resp="$( ( printf 'OPTIONS * RTSP/1.0\r\nCSeq: 1\r\nUser-Agent: DecisionChainProbe\r\n\r\n'; sleep 1 ) | nc -G 2 "$host" 7000 2>&1 | head -20 || true )"
  if echo "$resp" | rg -q 'RTSP/1.0 200'; then echo 1; else echo 0; fi
}

# NCM fe80 peers (best-effort from ifconfig)
ncm_fe80_targets() {
  local out=()
  for ifc in en12 en13; do
    if ifconfig "$ifc" >/dev/null 2>&1; then
      local a
      a="$(ifconfig "$ifc" 2>/dev/null | rg -m1 'inet6 fe80::[^ ]+' -or '$0' | awk '{print $2}' | sed 's/%.*//')"
      # peer guess: try common link-local via ndp or skip; use zone-local connect to device via fe80%ifc from prior runs when peer known
      if [[ -n "$a" ]]; then
        echo "${a}%${ifc}"
      fi
    fi
  done
  # known peer from prior method_cd_ncm_gate notes if present
  if [[ -n "${NCM_PEER_FE80:-}" ]]; then
    echo "$NCM_PEER_FE80"
  fi
}

# Try to learn NCM peer from recent evidence or arp-ish: parse ipv6 neighbors
learn_ncm_peer() {
  # Prefer last known from method run if file exists
  local hint="$ROOT/evidence/runs/20260715_215024_method_cd_ncm_gate/A_ncm_rtsp/probe/tcp_rtsp_ncm_fe80.txt"
  if [[ -f "$hint" ]]; then
    rg -o 'fe80::[^% \]]+%en1[23]' "$hint" 2>/dev/null | head -2 || true
  fi
  # ndp dump
  ndp -an 2>/dev/null | rg 'fe80::.* en1[23]' | awk '{print $1}' | head -4 || true
}

END=$(( $(date +%s) + DURATION ))
SEQ=0
PEERS="$( { ncm_fe80_targets; learn_ncm_peer; } | sort -u | tr '\n' ' ')"
echo "ncm_peers=$PEERS" | tee -a "$OUTDIR/meta.txt"

while [[ $(date +%s) -lt $END ]]; do
  SEQ=$((SEQ + 1))
  UTC="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  EPOCH_MS=$(( $(date +%s) * 1000 ))
  SDIR="$OUTDIR/samples/$(printf '%03d' "$SEQ")"
  mkdir -p "$SDIR"

  # USB
  set +e
  ioreg -r -n HomePod -l -w0 2>/dev/null | tee "$SDIR/usb_ioreg.txt" >/dev/null
  pid_dec="$(rg -m1 '"idProduct" = ([0-9]+)' -or '$1' "$SDIR/usb_ioreg.txt" 2>/dev/null || true)"
  sink="$(rg -m1 '"UsbPowerSinkAllocation" = ([0-9]+)' -or '$1' "$SDIR/usb_ioreg.txt" 2>/dev/null || echo na)"
  set -e
  case "$pid_dec" in
    4784) usb_pid=0x12B0 ;;
    4737) usb_pid=0x1281 ;;
    4647) usb_pid=0x1227 ;;
    "")   usb_pid=none ;;
    *)    usb_pid="dec:$pid_dec" ;;
  esac

  ncm_if=0
  ifconfig en12 >/dev/null 2>&1 && ncm_if=$((ncm_if + 1))
  ifconfig en13 >/dev/null 2>&1 && ncm_if=$((ncm_if + 1))
  ncm_ioreg=0
  rg -q 'AppleUSBNCM|NCM Control|NCM Data' "$SDIR/usb_ioreg.txt" 2>/dev/null && ncm_ioreg=1

  set +e
  xcrun devicectl list devices 2>/dev/null | tee "$SDIR/devicectl.txt" >/dev/null
  cd_line="$(rg '<DEVICE_NAME> \(2\)' "$SDIR/devicectl.txt" 2>/dev/null || echo none)"
  cd_tok=unknown
  echo "$cd_line" | rg -q 'connected' && cd_tok=connected
  echo "$cd_line" | rg -q 'unavailable' && cd_tok=unavailable
  echo "$cd_line" | rg -q 'available' && [[ "$cd_tok" != "connected" ]] && cd_tok=available
  set -e

  # Lockdown quick re-read of cached start keys + live plutil if present
  host_attached=""; trusted_host=""; external_connected=""
  if [[ -f "$OUTDIR/lockdown/host_keys_start.txt" ]]; then
    host_attached="$(rg -m1 'HostAttached[" ]*=.?([a-z0-9]+)' -or '$1' "$OUTDIR/lockdown/host_keys_start.txt" 2>/dev/null || true)"
    # plutil format: "HostAttached" => true
    host_attached="$(rg -m1 '"HostAttached" => ([a-z0-9]+)' -or '$1' "$OUTDIR/lockdown/host_keys_start.txt" 2>/dev/null || echo "$host_attached")"
    trusted_host="$(rg -m1 '"TrustedHostAttached" => ([a-z0-9]+)' -or '$1' "$OUTDIR/lockdown/host_keys_start.txt" 2>/dev/null || true)"
    external_connected="$(rg -m1 '"ExternalConnected" => ([a-z0-9]+)' -or '$1' "$OUTDIR/lockdown/host_keys_start.txt" 2>/dev/null || true)"
  fi
  # periodically refresh lockdown (every ~5 samples) without hammering
  if (( SEQ == 1 || SEQ % 5 == 0 )) && [[ -x "$LUNAPOD/tools/lockdown_domain_sweep" ]]; then
    set +e
    "$LUNAPOD/tools/lockdown_domain_sweep" \
      --outdir "$OUTDIR/lockdown/refresh_$SEQ" \
      --udid "$UDID" \
      --run-id "dchain_$SEQ" \
      --domains "$DOMAINS_FILE" \
      >"$SDIR/lockdown_refresh.txt" 2>&1
    find "$OUTDIR/lockdown/refresh_$SEQ" -name '*.plist' -print0 2>/dev/null \
      | xargs -0 -I{} plutil -p {} 2>/dev/null \
      | rg -i 'HostAttached|TrustedHost|ExternalConnected' \
      | tee "$SDIR/host_keys.txt" >/dev/null
    if [[ -f "$SDIR/host_keys.txt" ]]; then
      host_attached="$(rg -m1 '"HostAttached" => ([a-z0-9]+)' -or '$1' "$SDIR/host_keys.txt" 2>/dev/null || echo "$host_attached")"
      trusted_host="$(rg -m1 '"TrustedHostAttached" => ([a-z0-9]+)' -or '$1' "$SDIR/host_keys.txt" 2>/dev/null || echo "$trusted_host")"
      external_connected="$(rg -m1 '"ExternalConnected" => ([a-z0-9]+)' -or '$1' "$SDIR/host_keys.txt" 2>/dev/null || echo "$external_connected")"
      # also copy to rolling start for continuity
      cp "$SDIR/host_keys.txt" "$OUTDIR/lockdown/host_keys_start.txt" 2>/dev/null || true
    fi
    set -e
  fi

  # mDNS short browses
  dns_brief B "_airplay._tcp" "$SDIR/airplay_B.txt" 2
  dns_brief B "_raop._tcp" "$SDIR/raop_B.txt" 2
  dns_brief L "$AIRPLAY_NAME" "$SDIR/airplay_L.txt" 2 "_airplay._tcp"
  dns_brief L "$RAOP_NAME" "$SDIR/raop_L.txt" 2 "_raop._tcp"
  dns_brief L "$COMPANION_NAME" "$SDIR/companion_L.txt" 2 "_companion-link._tcp"

  ap_b=0; rg -q '<DEVICE_NAME> \(2\)' "$SDIR/airplay_B.txt" 2>/dev/null && ap_b=1
  ra_b=0; rg -q '<DEVICE_NAME> \(2\)|E66BF76214D9' "$SDIR/raop_B.txt" 2>/dev/null && ra_b=1
  ap_r=0; rg -q 'can be reached' "$SDIR/airplay_L.txt" 2>/dev/null && ap_r=1
  ra_r=0; rg -q 'can be reached' "$SDIR/raop_L.txt" 2>/dev/null && ra_r=1
  comp_r=0; rg -q 'can be reached' "$SDIR/companion_L.txt" 2>/dev/null && comp_r=1
  flags="$(rg -m1 'flags=([0-9a-fxA-F]+)' -or '$1' "$SDIR/airplay_L.txt" 2>/dev/null || echo)"
  comp_port="$(rg -m1 'can be reached at [^:]+:([0-9]+)' -or '$1' "$SDIR/companion_L.txt" 2>/dev/null || echo)"

  # RTSP wifi
  rtsp_wifi=0
  for ip in $KNOWN_IPS; do
    [[ "$(rtsp_ok_host "$ip")" == "1" ]] && rtsp_wifi=1
  done

  # RTSP + companion on NCM fe80
  rtsp_ncm=0
  companion_ncm=0
  for peer in $PEERS; do
    [[ -z "$peer" ]] && continue
    # strip notes
    if nc -z -G 1 "$peer" 7000 >/dev/null 2>&1; then
      # SYN-ACK alone isn't RTSP; still try OPTIONS
      if [[ "$(rtsp_ok_host "$peer")" == "1" ]]; then rtsp_ncm=1; fi
    fi
    for cp in ${comp_port:-49153} 49152 49153; do
      if nc -z -G 1 "$peer" "$cp" >/dev/null 2>&1; then companion_ncm=1; fi
    done
  done

  notes="mac_usb_state_sample"
  echo "$SEQ,$UTC,$EPOCH_MS,$usb_pid,$sink,$ncm_if,$ncm_ioreg,$cd_tok,${host_attached:-na},${trusted_host:-na},${external_connected:-na},$ap_b,$ap_r,$flags,$ra_b,$ra_r,$comp_r,${comp_port:-},$rtsp_wifi,$rtsp_ncm,$companion_ncm,$notes" >>"$CSV"

  {
    echo "# decision_chain sample $SEQ @ $UTC"
    echo "USB=$usb_pid sink=$sink NCM=$ncm_if/$ncm_ioreg CD=$cd_tok"
    echo "HostAttached=${host_attached:-na} Trusted=${trusted_host:-na} External=${external_connected:-na}"
    echo "AP Browse=$ap_b Resolve=$ap_r flags=$flags RAOP Browse=$ra_b"
    echo "Companion Resolve=$comp_r port=${comp_port:-na}"
    echo "RTSP wifi=$rtsp_wifi ncm_fe80=$rtsp_ncm companion_ncm=$companion_ncm"
  } | tee "$SDIR/SUMMARY.txt"

  # Sleep remaining of interval (mDNS already ate ~2s × few — target wall clock)
  # Use fixed INTERVAL sleep minus a small floor
  sleep "$INTERVAL" || true
done

# end lockdown snapshot
if [[ -x "$LUNAPOD/tools/lockdown_domain_sweep" ]]; then
  set +e
  "$LUNAPOD/tools/lockdown_domain_sweep" \
    --outdir "$OUTDIR/lockdown/end" \
    --udid "$UDID" \
    --run-id dchain_end \
    --domains "$DOMAINS_FILE" \
    >"$OUTDIR/lockdown/sweep_end.txt" 2>&1
  find "$OUTDIR/lockdown/end" -name '*.plist' -print0 2>/dev/null \
    | xargs -0 -I{} plutil -p {} 2>/dev/null \
    | rg -i 'HostAttached|TrustedHost|ExternalConnected' \
    | tee "$OUTDIR/lockdown/host_keys_end.txt"
  set -e
fi

if [[ -n "$USB_FAST_PID" ]]; then
  wait "$USB_FAST_PID" 2>/dev/null || true
fi

{
  echo "# DECISION_CHAIN PROBE SUMMARY"
  echo "outdir=$OUTDIR"
  echo "rows=$(($(wc -l <"$CSV") - 1))"
  echo "=== last 5 CSV rows ==="
  tail -5 "$CSV"
  echo "=== HostAttached start ==="
  cat "$OUTDIR/lockdown/host_keys_start.txt" 2>/dev/null || true
  echo "=== HostAttached end ==="
  cat "$OUTDIR/lockdown/host_keys_end.txt" 2>/dev/null || true
} | tee "$OUTDIR/SUMMARY.md"

echo "DONE $OUTDIR"
echo "$OUTDIR"
