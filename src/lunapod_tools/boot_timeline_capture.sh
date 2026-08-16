#!/bin/bash
# boot_timeline_capture.sh — measure USB→service milestones (ms) after reconnect.
# Usage: ./boot_timeline_capture.sh [LOGDIR]
# Operator: USB trennen → ENTER → USB wieder verbinden
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="${1:-$ROOT/logs/phase2/boot_timeline_$STAMP}"
mkdir -p "$LOGDIR"
OUT="$LOGDIR/boot_timeline.raw.txt"

now_ms() {
  python3 -c 'import time; print(int(time.time()*1000))'
}

check() {
  local what="$1"
  case "$what" in
    usb_present)
      ioreg -p IOUSB -n HomePod -r 2>/dev/null | grep -q 'HomePod@'
      ;;
    ios_driver)
      ioreg -p IOService -c AppleUSBHostiOSDevice -r 2>/dev/null | grep -q 'AppleUSBHostiOSDevice'
      ;;
    ncm_en)
      ifconfig en11 2>/dev/null | grep -q 'status: active' || ifconfig en12 2>/dev/null | grep -q 'status: active'
      ;;
    remotectl_ncm)
      /usr/libexec/remotectl list 2>/dev/null | grep -q 'ncm-1'
      ;;
    coredevice)
      xcrun devicectl list devices 2>/dev/null | grep -q 'AudioAccessory5,1.*available'
      ;;
    *)
      return 1
      ;;
  esac
}

echo "BOOT_TIMELINE_CAPTURE"
echo "Log: $OUT"
echo ""
echo "1) USB-C jetzt trennen (HomePod absent)"
echo "2) ENTER wenn getrennt"
read -r _ </dev/tty

echo "Warte auf absent..."
while check usb_present; do sleep 0.05; done
echo "absent bestätigt."

echo ""
echo "3) USB-C wieder verbinden — sofort nach Verbindung ENTER drücken"
read -r _ </dev/tty

T0=$(now_ms)
echo "T0_reconnect_mark_ms=$T0" | tee "$OUT"

declare -A HIT
MILESTONES=(usb_present ios_driver ncm_en remotectl_ncm coredevice)
LABELS=(USB_Enumeration AppleUSBHostiOSDevice NCM_Interface remotectl_ncm CoreDevice_available)

for i in "${!MILESTONES[@]}"; do
  HIT[${MILESTONES[$i]}]=""
done

END=$((T0 + 120000))
while [ "$(now_ms)" -lt "$END" ]; do
  for i in "${!MILESTONES[@]}"; do
    m="${MILESTONES[$i]}"
    [ -n "${HIT[$m]}" ] && continue
    if check "$m"; then
      t=$(now_ms)
      delta=$((t - T0))
      HIT[$m]=$delta
      echo "MILESTONE\t${LABELS[$i]}\tms=$delta" | tee -a "$OUT"
    fi
  done
  done=1
  for m in "${MILESTONES[@]}"; do
    [ -z "${HIT[$m]}" ] && done=0
  done
  [ "$done" -eq 1 ] && break
  sleep 0.05
done

{
  echo "BOOT_TIMELINE_END"
  echo "T0_ms=$T0"
  for i in "${!MILESTONES[@]}"; do
    m="${MILESTONES[$i]}"
    echo "${LABELS[$i]}_ms=${HIT[$m]:-timeout}"
  done
} | tee -a "$OUT"

echo "Fertig: $OUT"
