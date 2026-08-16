#!/bin/bash
# map_pid_12b0.sh — Read-only stack map for HomePod PID 0x12B0 (no pairing/restore changes).
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="$ROOT/logs/pid12b0_map/$STAMP"
mkdir -p "$LOGDIR"
REDACT='s/ECID:[0-9A-Fa-f]+/ECID:[REDACTED]/g;s/[0-9A-Fa-f]{16}/[REDACTED]/g;s/"UsbAppleDeviceECID" = [0-9]+/"UsbAppleDeviceECID" = [REDACTED]/g;s/"USB Serial Number" = "[^"]+"/"USB Serial Number" = "<REDACTED_DEVICE_ID>"/g;s/"kUSBSerialNumberString" = "[^"]+"/"kUSBSerialNumberString" = "<REDACTED_DEVICE_ID>"/g;s/IOMACAddress" = <[^>]+>/IOMACAddress" = <REDACTED>/g'

run() {
  local name="$1"
  shift
  echo "# $name"
  echo "# cmd: $*"
  "$@" 2>&1 | sed -E "$REDACT" || echo "(exit $?)"
  echo ""
}

{
  echo "MAP_START stamp=$STAMP"
  echo "constraints=read-only no-restore no-firmware no-pairing-change"
  echo ""

  run "ioreg_usb_homepod" ioreg -p IOUSB -n HomePod -r -l -w 0
  run "ioreg_ios_device_driver" ioreg -p IOService -c AppleUSBHostiOSDevice -r -l -w 0
  run "ioreg_homepod_interfaces" bash -c 'ioreg -p IOUSB -n HomePod -r -l -w 0 | awk "/IOUserClientCreator|UsbExclusiveOwner|IOClass|BSD Name|bInterfaceNumber|kUSBString|AppleUSBNCM|idProductArray/"'

  run "irecovery_m" /opt/homebrew/bin/irecovery -m
  run "irecovery_q" /opt/homebrew/bin/irecovery -q

  run "remotectl_list" /usr/libexec/remotectl list
  run "remotectl_show_ncm" /usr/libexec/remotectl show ncm-1
  run "remotectl_dump_local_ports" /usr/libexec/remotectl dump-local-ports
  run "remotectl_dumpstate" bash -c '/usr/libexec/remotectl dumpstate 2>&1 | sed -n "/Found ncm-1/,/^Identity:/p"'

  run "devicectl_list" xcrun devicectl list devices
  run "ifconfig_ncm" bash -c 'ifconfig en11 en12 2>/dev/null'
  run "netstat_ncm" bash -c 'netstat -rn | grep -E "en11|en12" || true'

  run "ps_mobile_stack" bash -c 'ps aux | egrep "usbmuxd|AMPDevice|audioaccessoryd|remoted|MDRemoteService" | grep -v egrep || true'

  echo "MAP_END"
} | tee "$LOGDIR/map.stdout.txt" | sed -E "$REDACT" >"$LOGDIR/map_redacted.txt"

cp "$LOGDIR/map_redacted.txt" "$ROOT/exports/homepod_pid_12b0_map_latest.txt"

echo "Wrote $LOGDIR/map_redacted.txt"
