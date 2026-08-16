#!/usr/bin/env bash
# g5b_timing_sampler.sh — timed AirPlay/RAOP/USB/CoreDevice samples for G5b / matrix #3,#4,#12–15,#28
# Usage:
#   ./tools/g5b_timing_sampler.sh <outdir> <label> <seconds> <interval>
# Example:
#   ./tools/g5b_timing_sampler.sh evidence/runs/.../mac_phase 180 10
set -euo pipefail
PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:${PATH:-}"
OUT="${1:?outdir}"
LABEL="${2:?label}"
SECONDS_TOTAL="${3:?seconds}"
INTERVAL="${4:?interval}"
mkdir -p "$OUT"
UDID="${UDID:-}"  # required: export UDID=<YOUR_UDID>
END=$(( $(date +%s) + SECONDS_TOTAL ))
i=0
echo "start_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ) label=$LABEL total=${SECONDS_TOTAL}s interval=${INTERVAL}s" | tee "$OUT/meta.txt"
: >"$OUT/timeline.csv"
echo "i,utc,usb_pid,sink,cd_state,airplay_browse_wz2,airplay_resolve_ok,airplay_flags,raop_browse_wz2,raop_resolve_ok,raop_sf,hap_ok,companion_ok" >>"$OUT/timeline.csv"

while [[ $(date +%s) -lt $END ]]; do
  i=$((i + 1))
  utc="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  sample="$OUT/sample_$(printf '%03d' "$i")"
  mkdir -p "$sample"

  # USB
  pid=""; sink="na"
  if ioreg -r -n HomePod -l -w0 2>/dev/null | tee "$sample/ioreg.txt" >/dev/null; then
    pid="$(rg -m1 '"idProduct" = ([0-9]+)' -or '$1' "$sample/ioreg.txt" 2>/dev/null || true)"
    sink="$(rg -m1 '"UsbPowerSinkAllocation" = ([0-9]+)' -or '$1' "$sample/ioreg.txt" 2>/dev/null || echo na)"
  fi
  case "$pid" in
    4784) usb_pid=0x12B0 ;;
    4737) usb_pid=0x1281 ;;
    "") usb_pid=none ;;
    *) usb_pid="dec:$pid" ;;
  esac

  cd_state="$(xcrun devicectl list devices 2>/dev/null | rg '<DEVICE_NAME> \(2\)' || echo none)"
  echo "$cd_state" >"$sample/devicectl_line.txt"
  # simplify state token
  cd_tok="unknown"
  echo "$cd_state" | rg -q 'connected' && cd_tok=connected
  echo "$cd_state" | rg -q 'unavailable' && cd_tok=unavailable
  echo "$cd_state" | rg -q 'available' && cd_tok=available
  echo "$cd_state" | rg -q 'connecting' && cd_tok=connecting

  # short mdns
  set +e
  ( dns-sd -B _airplay._tcp local. >"$sample/airplay_B.txt" 2>&1 & sp=$!; sleep 3; kill $sp 2>/dev/null; wait $sp 2>/dev/null )
  ( dns-sd -B _raop._tcp local. >"$sample/raop_B.txt" 2>&1 & sp=$!; sleep 3; kill $sp 2>/dev/null; wait $sp 2>/dev/null )
  ( dns-sd -L "<DEVICE_NAME>" _airplay._tcp local. >"$sample/airplay_L.txt" 2>&1 & sp=$!; sleep 3; kill $sp 2>/dev/null; wait $sp 2>/dev/null )
  ( dns-sd -L "E66BF76214D9@<DEVICE_NAME>" _raop._tcp local. >"$sample/raop_L.txt" 2>&1 & sp=$!; sleep 3; kill $sp 2>/dev/null; wait $sp 2>/dev/null )
  ( dns-sd -L "HomePodSensor 138543" _hap._tcp local. >"$sample/hap_L.txt" 2>&1 & sp=$!; sleep 2; kill $sp 2>/dev/null; wait $sp 2>/dev/null )
  ( dns-sd -L "<DEVICE_NAME>" _companion-link._tcp local. >"$sample/companion_L.txt" 2>&1 & sp=$!; sleep 2; kill $sp 2>/dev/null; wait $sp 2>/dev/null )
  set -e

  ap_b=0; rg -q '<DEVICE_NAME> \(2\)' "$sample/airplay_B.txt" 2>/dev/null && ap_b=1
  ra_b=0; rg -q '<DEVICE_NAME> \(2\)|E66BF76214D9' "$sample/raop_B.txt" 2>/dev/null && ra_b=1
  ap_r=0; flags=""; rg -q 'can be reached' "$sample/airplay_L.txt" 2>/dev/null && ap_r=1
  flags="$(rg -m1 'flags=([0-9a-fxA-F]+)' -or '$1' "$sample/airplay_L.txt" 2>/dev/null || echo)"
  ra_r=0; sf=""; rg -q 'can be reached' "$sample/raop_L.txt" 2>/dev/null && ra_r=1
  sf="$(rg -m1 'sf=([0-9a-fxA-F]+)' -or '$1' "$sample/raop_L.txt" 2>/dev/null || echo)"
  hap=0; rg -q 'can be reached' "$sample/hap_L.txt" 2>/dev/null && hap=1
  comp=0; rg -q 'can be reached' "$sample/companion_L.txt" 2>/dev/null && comp=1

  echo "$i,$utc,$usb_pid,$sink,$cd_tok,$ap_b,$ap_r,$flags,$ra_b,$ra_r,$sf,$hap,$comp" | tee -a "$OUT/timeline.csv"
  echo "[$LABEL $i] $utc usb=$usb_pid sink=$sink cd=$cd_tok AP_B=$ap_b AP_R=$ap_r flags=$flags RAOP_B=$ra_b RAOP_R=$ra_r"
  sleep "$INTERVAL"
done
echo "end_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)" | tee -a "$OUT/meta.txt"
