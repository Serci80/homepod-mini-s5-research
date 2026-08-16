#!/bin/bash
# watch_homepod_usb_mode.sh — USB/Recovery watcher with alerts and snapshots.
# Usage:
#   watch_homepod_usb_mode.sh DURATION_SEC LOGFILE [INTERVAL_SEC] [SNAPSHOT_DIR] [LABEL]
# Env: IRECOVERY, REMOTECTL, INTERVAL (override)
set -u
DURATION="${1:-30}"
LOG="${2:-/dev/stdout}"
INTERVAL="${3:-${INTERVAL:-0.2}}"
SNAPDIR="${4:-}"
LABEL="${5:-watch}"
IRECOVERY="${IRECOVERY:-/opt/homebrew/bin/irecovery}"
REMOTECTL="${REMOTECTL:-/usr/libexec/remotectl}"
REDACT='s/ECID:[0-9A-Fa-f]*/ECID:[REDACTED]/g'

apple_devices() {
  ioreg -p IOUSB -l -w 0 2>/dev/null | awk '
    function flush() {
      if (v == 1452 && p > 0) {
        printf "apple_dev vid=0x%04x pid=0x%04x name=%s;", v, p, (n != "" ? n : "unknown")
      }
      v = 0; p = 0; n = ""
    }
    /\+-o / { flush() }
    /"idVendor"/ { v = $3 + 0 }
    /"idProduct"/ { p = $3 + 0 }
    /"USB Product Name"/ { split($0, a, "\""); n = a[4] }
    END { flush() }'
}

snapshot() {
  local block prod speed ncm ifc rctl irec_m irec_q irec_ok vid pid usb apple
  block=$(ioreg -p IOUSB -l -w 0 2>/dev/null | awk '/\+-o HomePod@/,/^  [^ ]/')
  vid=$(echo "$block" | awk -F'= ' '/idVendor/{gsub(/;/,"",$2); print $2; exit}')
  pid=$(echo "$block" | awk -F'= ' '/idProduct/{gsub(/;/,"",$2); print $2; exit}')
  prod=$(echo "$block" | awk -F'"' '/"USB Product Name"/{print $4; exit}')
  speed=$(echo "$block" | awk -F'"' '/"device_speed"/{print $2; exit}')
  if [ -x "$REMOTECTL" ]; then
    rctl=$( "$REMOTECTL" list 2>/dev/null | grep -c 'ncm-' || echo 0)
  else
    rctl=na
  fi
  if ioreg -p IOUSB -l -w 0 2>/dev/null | grep -q "NCM Data"; then
    ncm=yes
  elif [ "$rctl" != "na" ] && [ "$rctl" -gt 0 ] 2>/dev/null; then
    ncm=yes
  else
    ncm=no
  fi
  ifc=$(ioreg -p IOUSB -l -w 0 2>/dev/null | awk '
    /\+-o HomePod@/{hp=1} hp && /bInterfaceClass/{gsub(/[^0-9]/,"",$3); printf "%s,", $3} END{print ""}' | sed 's/,$//')
  if [ -x "$IRECOVERY" ]; then
    irec_m=$( "$IRECOVERY" -m 2>&1 | head -3 | tr '\n' ' ' | sed "$REDACT" )
    irec_q=$( "$IRECOVERY" -q 2>&1 | head -3 | tr '\n' ' ' | sed "$REDACT" )
    if echo "$irec_m $irec_q" | grep -qi "unable to connect"; then irec_ok=no; else irec_ok=yes; fi
  else
    irec_m=irecovery_missing
    irec_q=irecovery_missing
    irec_ok=no
  fi
  apple=$(apple_devices)
  if [ -n "${vid:-}" ] && [ -n "${pid:-}" ]; then
    usb=$(printf "vid=0x%04x pid=0x%04x" "$vid" "$pid")
    hp=present
  else
    usb="absent"
    hp=absent
  fi
  printf "ts=%s hp=%s %s prod=%s speed=%s ncm=%s ifc=%s apple_all=%s remotectl_ncm=%s irecovery_ok=%s irecovery_m=%s irecovery_q=%s\n" \
    "$(date -u +%Y-%m-%dT%H:%M:%SZ)" \
    "$hp" "$usb" "${prod:-na}" "${speed:-na}" "$ncm" "${ifc:-na}" "${apple:-none}" "$rctl" "$irec_ok" "$irec_m" "$irec_q"
}

save_snapshot() {
  local reason="$1" ts snapfile
  [ -n "$SNAPDIR" ] || return 0
  mkdir -p "$SNAPDIR"
  ts=$(date -u +%Y%m%dT%H%M%SZ)
  snapfile="$SNAPDIR/${LABEL}_${reason}_${ts}.txt"
  {
    echo "SNAPSHOT reason=$reason label=$LABEL ts=$ts"
    snapshot
    echo "--- ioreg HomePod block ---"
    ioreg -p IOUSB -l -w 0 2>/dev/null | awk '/\+-o HomePod@/,/^  [^ ]/' | head -80
    echo "--- apple usb (vid 0x05ac) ---"
    ioreg -p IOUSB -l -w 0 2>/dev/null | awk '/idVendor/{v=$3} /idProduct/{p=$3} /USB Product Name/{print v,p,$0}' | grep -i 1452 | head -20
    echo "--- irecovery -q ---"
    [ -x "$IRECOVERY" ] && "$IRECOVERY" -q 2>&1 | sed "$REDACT" | head -20
  } >"$snapfile" 2>&1
  echo "SNAPSHOT_SAVED $snapfile" >>"$LOG"
}

state_key() {
  sed 's/^ts=[^ ]* //;s/ irecovery_m=.*//;s/ irecovery_q=.*//'
}

prev=""
prev_pid=""
prev_ncm=""
prev_ifc=""
prev_hp=""
prev_apple=""
prev_irec_alert=0
end=$(( $(date +%s) + DURATION ))

{
  echo "WATCH_START label=$LABEL duration_s=$DURATION interval_s=$INTERVAL"
  snap=$(snapshot)
  echo "STATE $snap"
  prev=$(echo "$snap" | state_key)
  prev_pid=$(echo "$snap" | sed -n 's/.*pid=\(0x[0-9a-fA-F]*\).*/\1/p')
  prev_ncm=$(echo "$snap" | sed -n 's/.* ncm=\([^ ]*\).*/\1/p')
  prev_ifc=$(echo "$snap" | sed -n 's/.* ifc=\([^ ]*\).*/\1/p')
  prev_hp=$(echo "$snap" | sed -n 's/.* hp=\([^ ]*\).*/\1/p')
  prev_apple=$(echo "$snap" | sed -n 's/.*apple_all=\([^ ]*\).*/\1/p')

  while [ "$(date +%s)" -lt "$end" ]; do
    snap=$(snapshot)
    key=$(echo "$snap" | state_key)
    cur_pid=$(echo "$snap" | sed -n 's/.*pid=\(0x[0-9a-fA-F]*\).*/\1/p')
    cur_ncm=$(echo "$snap" | sed -n 's/.* ncm=\([^ ]*\).*/\1/p')
    cur_ifc=$(echo "$snap" | sed -n 's/.* ifc=\([^ ]*\).*/\1/p')
    cur_hp=$(echo "$snap" | sed -n 's/.* hp=\([^ ]*\).*/\1/p')
    cur_apple=$(echo "$snap" | sed -n 's/.*apple_all=\([^ ]*\).*/\1/p')
    irec_ok=$(echo "$snap" | sed -n 's/.*irecovery_ok=\([^ ]*\).*/\1/p')

    if [ "$key" != "$prev" ]; then
      echo "CHANGE $snap"
      prev="$key"
    fi

    if [ -n "$cur_pid" ] && [ -n "$prev_pid" ] && [ "$cur_pid" != "$prev_pid" ]; then
      echo "ALERT PID_CHANGE $snap"
      save_snapshot "pid_change"
      prev_pid="$cur_pid"
    elif [ -n "$cur_pid" ]; then prev_pid="$cur_pid"; fi

    if [ "$prev_ncm" = "yes" ] && [ "$cur_ncm" = "no" ]; then
      echo "ALERT NCM_LOST $snap"
      save_snapshot "ncm_lost"
    fi
    prev_ncm="$cur_ncm"

    if [ -n "$prev_ifc" ] && [ "$cur_ifc" != "$prev_ifc" ]; then
      echo "ALERT IFC_CHANGE $snap"
      save_snapshot "ifc_change"
    fi
    prev_ifc="$cur_ifc"

    if [ "$prev_hp" = "present" ] && [ "$cur_hp" = "absent" ]; then
      echo "ALERT DEVICE_VANISH $snap"
      save_snapshot "device_vanish"
    elif [ "$prev_hp" = "absent" ] && [ "$cur_hp" = "present" ]; then
      echo "ALERT DEVICE_APPEAR $snap"
      save_snapshot "device_appear"
    fi
    prev_hp="$cur_hp"

    if [ "$cur_apple" != "$prev_apple" ]; then
      echo "ALERT APPLE_USB_CHANGE $snap"
      save_snapshot "apple_usb_change"
      prev_apple="$cur_apple"
    fi

    if [ "$irec_ok" = "yes" ] && [ "$prev_irec_alert" -eq 0 ]; then
      echo "ALERT IRECOVERY_OK $snap"
      save_snapshot "irecovery_ok"
      prev_irec_alert=1
    fi

    sleep "$INTERVAL"
  done
  echo "WATCH_END"
} >>"$LOG" 2>&1
