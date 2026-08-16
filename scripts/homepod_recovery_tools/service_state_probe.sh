#!/usr/bin/env bash
# service_state_probe.sh — immediate post-transition service check
# Checks: USB, NCM, CoreDevice, AirPlay Browse/Resolve, RAOP, Companion, HAP, RTSP :7000
#
# Usage:
#   ./tools/service_state_probe.sh <outdir> [label]
# Env:
#   UDID (default HomePod mini <DEVICE_NAME>)
#   AIRPLAY_NAME / RAOP_NAME / HAP_NAME / COMPANION_NAME
#   KNOWN_IPS (space-separated fallbacks, default <PRIVATE_IP>)
set -euo pipefail
PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:${PATH:-}"

OUT="${1:?outdir}"
LABEL="${2:-probe}"
mkdir -p "$OUT"
UDID="${UDID:-}"  # required: export UDID=<YOUR_UDID>
AIRPLAY_NAME="${AIRPLAY_NAME:-<DEVICE_NAME>}"
RAOP_NAME="${RAOP_NAME:-E66BF76214D9@<DEVICE_NAME>}"
HAP_NAME="${HAP_NAME:-HomePodSensor 138543}"
COMPANION_NAME="${COMPANION_NAME:-<DEVICE_NAME>}"
KNOWN_IPS="${KNOWN_IPS:-<PRIVATE_IP>}"

UTC="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
{
  echo "utc=$UTC"
  echo "label=$LABEL"
  echo "udid=$UDID"
} >"$OUT/meta.txt"

dns_brief() {
  local mode="$1" arg="$2" file="$3" secs="${4:-3}"
  set +e
  case "$mode" in
    B)
      ( dns-sd -B "$arg" local. >"$file" 2>&1 & local sp=$!; sleep "$secs"; kill $sp 2>/dev/null; wait $sp 2>/dev/null )
      ;;
    L)
      local name="$arg"
      local type="$5"
      ( dns-sd -L "$name" "$type" local. >"$file" 2>&1 & local sp=$!; sleep "$secs"; kill $sp 2>/dev/null; wait $sp 2>/dev/null )
      ;;
  esac
  set -e
}

# --- USB ---
set +e
ioreg -r -n HomePod -l -w0 2>/dev/null | tee "$OUT/usb_ioreg.txt" >/dev/null
pid_dec="$(rg -m1 '"idProduct" = ([0-9]+)' -or '$1' "$OUT/usb_ioreg.txt" 2>/dev/null || true)"
sink="$(rg -m1 '"UsbPowerSinkAllocation" = ([0-9]+)' -or '$1' "$OUT/usb_ioreg.txt" 2>/dev/null || echo na)"
set -e
case "$pid_dec" in
  4784) usb_pid=0x12B0 ;;   # BootedOS
  4737) usb_pid=0x1281 ;;   # Recovery
  4647) usb_pid=0x1227 ;;   # DFU
  "")   usb_pid=none ;;
  *)    usb_pid="dec:$pid_dec" ;;
esac
echo "$usb_pid" >"$OUT/usb_pid.txt"
echo "$sink" >"$OUT/usb_sink.txt"

# --- NCM (interfaces + ioreg presence) ---
{
  echo "=== ifconfig en12/en13 (historical NCM) ==="
  ifconfig en12 2>&1 || true
  ifconfig en13 2>&1 || true
  echo "=== ifconfig | rg AppleUSB/NCM-ish ==="
  ifconfig -a 2>/dev/null | rg -n -i 'en1[0-9]|ncm|appleusb' || echo "(no match)"
  echo "=== ioreg NCM interfaces ==="
  rg -n 'NCM |AppleUSBNCM|UsbNcm' "$OUT/usb_ioreg.txt" 2>/dev/null || echo "(no NCM in HomePod ioreg)"
} >"$OUT/ncm.txt"
ncm_if=0
ifconfig en12 >/dev/null 2>&1 && ncm_if=$((ncm_if + 1))
ifconfig en13 >/dev/null 2>&1 && ncm_if=$((ncm_if + 1))
ncm_ioreg=0
rg -q 'AppleUSBNCM|NCM Control|NCM Data' "$OUT/usb_ioreg.txt" 2>/dev/null && ncm_ioreg=1
echo "ncm_ifaces=$ncm_if ncm_ioreg=$ncm_ioreg" >"$OUT/ncm_summary.txt"

# --- CoreDevice ---
set +e
xcrun devicectl list devices 2>/dev/null | tee "$OUT/devicectl_list.txt" >/dev/null
cd_line="$(rg '<DEVICE_NAME> \(2\)' "$OUT/devicectl_list.txt" 2>/dev/null || echo none)"
echo "$cd_line" >"$OUT/devicectl_line.txt"
cd_tok=unknown
echo "$cd_line" | rg -q 'connected' && cd_tok=connected
echo "$cd_line" | rg -q 'unavailable' && cd_tok=unavailable
echo "$cd_line" | rg -q 'available' && cd_tok=available
echo "$cd_line" | rg -q 'connecting' && cd_tok=connecting
[[ "$cd_line" == "none" ]] && cd_tok=none
echo "$cd_tok" >"$OUT/coredevice_state.txt"
set -e

# --- mDNS Browse / Resolve ---
dns_brief B "_airplay._tcp" "$OUT/airplay_B.txt" 3
dns_brief B "_raop._tcp" "$OUT/raop_B.txt" 3
dns_brief L "$AIRPLAY_NAME" "$OUT/airplay_L.txt" 3 "_airplay._tcp"
dns_brief L "$RAOP_NAME" "$OUT/raop_L.txt" 3 "_raop._tcp"
dns_brief L "$COMPANION_NAME" "$OUT/companion_L.txt" 3 "_companion-link._tcp"
dns_brief L "$HAP_NAME" "$OUT/hap_L.txt" 2 "_hap._tcp"

ap_b=0; rg -q '<DEVICE_NAME> \(2\)' "$OUT/airplay_B.txt" 2>/dev/null && ap_b=1
ra_b=0; rg -q '<DEVICE_NAME> \(2\)|E66BF76214D9' "$OUT/raop_B.txt" 2>/dev/null && ra_b=1
ap_r=0; rg -q 'can be reached' "$OUT/airplay_L.txt" 2>/dev/null && ap_r=1
ra_r=0; rg -q 'can be reached' "$OUT/raop_L.txt" 2>/dev/null && ra_r=1
comp_r=0; rg -q 'can be reached' "$OUT/companion_L.txt" 2>/dev/null && comp_r=1
hap_r=0; rg -q 'can be reached' "$OUT/hap_L.txt" 2>/dev/null && hap_r=1
flags="$(rg -m1 'flags=([0-9a-fxA-F]+)' -or '$1' "$OUT/airplay_L.txt" 2>/dev/null || echo)"
sf="$(rg -m1 'sf=([0-9a-fxA-F]+)' -or '$1' "$OUT/raop_L.txt" 2>/dev/null || echo)"
comp_port="$(rg -m1 'can be reached at [^:]+:([0-9]+)' -or '$1' "$OUT/companion_L.txt" 2>/dev/null || echo)"
hap_port="$(rg -m1 'can be reached at [^:]+:([0-9]+)' -or '$1' "$OUT/hap_L.txt" 2>/dev/null || echo)"
airplay_port="$(rg -m1 'can be reached at [^:]+:([0-9]+)' -or '$1' "$OUT/airplay_L.txt" 2>/dev/null || echo 7000)"

# Resolve IPs from airplay + companion + known
{
  rg -o '([0-9]{1,3}\.){3}[0-9]{1,3}' "$OUT/airplay_L.txt" "$OUT/companion_L.txt" "$OUT/hap_L.txt" 2>/dev/null || true
  for ip in $KNOWN_IPS; do echo "$ip"; done
} | sort -u >"$OUT/ips.txt"

# --- TCP / RTSP ---
{
  echo "utc=$UTC"
  rtsp_any=0
  while read -r ip; do
    [[ -z "$ip" ]] && continue
    echo "--- $ip ---"
    for p in 7000 7001 ${comp_port:-} ${hap_port:-} 49152 49153; do
      [[ -z "$p" ]] && continue
      if nc -z -G 2 "$ip" "$p" >/dev/null 2>&1; then
        echo "OPEN $ip:$p"
      else
        echo "CLOSED/REFUSED $ip:$p"
      fi
    done
    echo "=== RTSP OPTIONS $ip:7000 ==="
    resp="$( ( printf 'OPTIONS * RTSP/1.0\r\nCSeq: 1\r\nUser-Agent: LunaServiceProbe\r\n\r\n'; sleep 2 ) | nc -G 3 "$ip" 7000 2>&1 | head -40 || true )"
    echo "$resp"
    if echo "$resp" | rg -q 'RTSP/1.0 200'; then
      rtsp_any=1
      echo "RTSP_OK $ip"
    elif echo "$resp" | rg -qi 'Connection refused|Errno 61'; then
      echo "RTSP_REFUSED $ip"
    else
      echo "RTSP_OTHER $ip"
    fi
  done <"$OUT/ips.txt"
  echo "rtsp_any=$rtsp_any"
} | tee "$OUT/tcp_rtsp.txt" >/dev/null
rtsp_ok=0
rg -q 'RTSP_OK' "$OUT/tcp_rtsp.txt" 2>/dev/null && rtsp_ok=1

# --- CSV + SUMMARY ---
# header once if master CSV provided via MASTER_CSV
row="$LABEL,$UTC,$usb_pid,$sink,$cd_tok,$ncm_if,$ncm_ioreg,$ap_b,$ap_r,$flags,$ra_b,$ra_r,$sf,$comp_r,${comp_port:-},$hap_r,${hap_port:-},$rtsp_ok"
echo "$row" >"$OUT/row.csv"
if [[ -n "${MASTER_CSV:-}" ]]; then
  if [[ ! -f "$MASTER_CSV" ]]; then
    echo "label,utc,usb_pid,sink,cd_state,ncm_ifaces,ncm_ioreg,airplay_browse,airplay_resolve,airplay_flags,raop_browse,raop_resolve,raop_sf,companion_resolve,companion_port,hap_resolve,hap_port,rtsp_ok" >"$MASTER_CSV"
  fi
  echo "$row" >>"$MASTER_CSV"
fi

{
  echo "# Service probe: $LABEL @ $UTC"
  echo "USB pid=$usb_pid sink=$sink"
  echo "NCM ifaces=$ncm_if ioreg=$ncm_ioreg"
  echo "CoreDevice=$cd_tok"
  echo "AirPlay Browse=$ap_b Resolve=$ap_r flags=$flags"
  echo "RAOP Browse=$ra_b Resolve=$ra_r sf=$sf"
  echo "Companion Resolve=$comp_r port=${comp_port:-na}"
  echo "HAP Resolve=$hap_r port=${hap_port:-na}"
  echo "RTSP :7000 ok=$rtsp_ok"
} | tee "$OUT/SUMMARY.txt"

echo "PROBE_OK label=$LABEL out=$OUT"
