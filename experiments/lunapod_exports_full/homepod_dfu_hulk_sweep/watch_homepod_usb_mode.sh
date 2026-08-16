#!/bin/bash
# watch_homepod_usb_mode.sh — USB/Recovery state watcher (250 ms), log on change.
# Usage: watch_homepod_usb_mode.sh [duration_sec] [logfile]
set -u
DURATION="${1:-30}"
LOG="${2:-/dev/stdout}"
INTERVAL=0.25
IRECOVERY="${IRECOVERY:-/opt/homebrew/bin/irecovery}"
REMOTECTL="${REMOTECTL:-/usr/libexec/remotectl}"
REDACT_ECID='s/ECID:[0-9A-Fa-f]*/ECID:[REDACTED]/g'

snapshot() {
  local prod speed ncm ifc rctl irec_m irec_q vid pid block
  block=$(ioreg -p IOUSB -l -w 0 2>/dev/null | awk '/\+-o HomePod@/,/^  [^ ]/')
  vid=$(echo "$block" | awk -F'= ' '/idVendor/{gsub(/;/,"",$2); print $2; exit}')
  pid=$(echo "$block" | awk -F'= ' '/idProduct/{gsub(/;/,"",$2); print $2; exit}')
  prod=$(echo "$block" | awk -F'"' '/"USB Product Name"/{print $4; exit}')
  speed=$(echo "$block" | awk -F'"' '/"device_speed"/{print $2; exit}')
  if ioreg -p IOUSB -l -w 0 2>/dev/null | grep -q "NCM Data"; then ncm=yes; else ncm=no; fi
  ifc=$(echo "$block" | awk -F'= ' '/bInterfaceClass/{gsub(/;/,"",$2); printf "%s,", $2}' | sed 's/,$//')
  if [ -x "$REMOTECTL" ]; then
    rctl=$( "$REMOTECTL" list 2>/dev/null | grep -c 'ncm-' || echo 0)
  else
    rctl=na
  fi
  if [ -x "$IRECOVERY" ]; then
    irec_m=$( "$IRECOVERY" -m 2>&1 | head -1 | sed "$REDACT_ECID" )
    irec_q=$( "$IRECOVERY" -q 2>&1 | head -1 | sed "$REDACT_ECID" )
  else
    irec_m=irecovery_missing
    irec_q=irecovery_missing
  fi
  if [ -n "${vid:-}" ] && [ -n "${pid:-}" ]; then
    usb=$(printf "vid=0x%04x pid=0x%04x" "$vid" "$pid")
  else
    usb="absent"
  fi
  printf "ts=%s %s prod=%s speed=%s ncm=%s ifc=%s remotectl_ncm=%s irecovery_m=%s irecovery_q=%s\n" \
    "$(date -u +%Y-%m-%dT%H:%M:%SZ)" \
    "$usb" "${prod:-na}" "${speed:-na}" "$ncm" "${ifc:-na}" "$rctl" "$irec_m" "$irec_q"
}

prev=""
end=$(( $(date +%s) + DURATION ))
{
  echo "WATCH_START duration_s=$DURATION interval_ms=250"
  snap=$(snapshot)
  echo "STATE $snap"
  prev=$(echo "$snap" | sed 's/^ts=[^ ]* //')
  while [ "$(date +%s)" -lt "$end" ]; do
    snap=$(snapshot)
    key=$(echo "$snap" | sed 's/^ts=[^ ]* //')
    if [ "$key" != "$prev" ]; then
      echo "CHANGE $snap"
      prev="$key"
    fi
    sleep "$INTERVAL"
  done
  echo "WATCH_END"
} >>"$LOG" 2>&1
