#!/bin/bash
# capture_state_snapshot.sh — reproduzierbarer Zustandscapture (BootedOS oder Recovery)
# Usage: capture_state_snapshot.sh <outdir> [note]
set -euo pipefail
OUT="${1:?outdir}"
NOTE="${2:-}"
mkdir -p "$OUT"
TS=$(date +%Y%m%d_%H%M%S)
export PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:${PATH:-}"

{
  echo "ts_local=$(date '+%Y-%m-%d %H:%M:%S %z')"
  echo "ts_utc=$(date -u '+%Y-%m-%dT%H:%M:%SZ')"
  echo "note=$NOTE"
  echo "host=$(scutil --get ComputerName 2>/dev/null || true)"
} > "$OUT/meta.txt"

system_profiler SPUSBDataType 2>/dev/null | tee "$OUT/usb_sp.txt" >/dev/null || true
ioreg -r -n HomePod -l -w0 2>/dev/null | tee "$OUT/usb_ioreg_homepod.txt" >/dev/null || true
ioreg -p IOUSB -l -w0 2>/dev/null | rg -n -i 'HomePod|12[Bb]0|1281|1227|UsbPowerSink|idProduct|Device Speed' | tee "$OUT/usb_ioreg_hits.txt" || true

xcrun devicectl list devices 2>&1 | tee "$OUT/devicectl_list.txt" || true
/usr/libexec/remotectl list 2>&1 | tee "$OUT/remotectl_list.txt" || true

# mdns short browses (perl alarm; timeout may be missing)
for pair in "_airplay._tcp:mdns_airplay" "_raop._tcp:mdns_raop" "_hap._tcp:mdns_hap" "_companion-link._tcp:mdns_companion"; do
  svc="${pair%%:*}"
  fn="${pair##*:}"
  # dns-sd does not exit; run briefly then kill (set +e around alarm)
  set +e
  ( dns-sd -B "$svc" local. > "$OUT/${fn}.txt" 2>&1 &
    dspid=$!
    sleep 4
    kill "$dspid" 2>/dev/null
    wait "$dspid" 2>/dev/null
  )
  set -e
done

if command -v irecovery >/dev/null 2>&1; then
  irecovery -q > "$OUT/irecovery_q.txt" 2>&1 || echo "irecovery_exit=$?" >> "$OUT/irecovery_q.txt"
fi

echo "CAPTURE_OK out=$OUT ts=$TS" | tee "$OUT/CAPTURE_OK.txt"
