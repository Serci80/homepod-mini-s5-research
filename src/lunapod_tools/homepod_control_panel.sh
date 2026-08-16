#!/usr/bin/env bash
# HomePod Control Panel — Status / Recovery (lokal)
# Keine Auto-Aktion beim Start. Sleep/Wake deaktiviert. Exit Recovery deaktiviert.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CFG="$ROOT/config/homepod_local.json"
MD_BIN="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
ENTER_SRC="$ROOT/source/enter_recovery_once.c"
ENTER_BIN="$ROOT/tools/enter_recovery_once"

red()  { printf '\033[31m%s\033[0m\n' "$*"; }
grn()  { printf '\033[32m%s\033[0m\n' "$*"; }
ylw()  { printf '\033[33m%s\033[0m\n' "$*"; }
dim()  { printf '\033[2m%s\033[0m\n' "$*"; }

load_config() {
  if [[ ! -f "$CFG" ]]; then
    red "Fehlt: config/homepod_local.json"
    ylw "Kopiere config/homepod_local.example.json → config/homepod_local.json und trage IDs ein."
    exit 1
  fi
  UDID="$(python3 -c "import json;print(json.load(open('$CFG')).get('udid',''))" 2>/dev/null || true)"
  CORE_UUID="$(python3 -c "import json;print(json.load(open('$CFG')).get('coredevice_uuid',''))" 2>/dev/null || true)"
  DISPLAY="$(python3 -c "import json;print(json.load(open('$CFG')).get('display_name','HomePod'))" 2>/dev/null || true)"
  if [[ -z "$UDID" || -z "$CORE_UUID" || "$UDID" == \<REDACTED_* ]]; then
    red "config/homepod_local.json unvollständig oder Platzhalter."
    exit 1
  fi
}

usb_pid() {
  ioreg -p IOUSB -l -w 0 2>/dev/null | awk '
    /"USB Product Name"|kUSBProductString/ { name=$0 }
    /"idProduct"/ {
      if (name ~ /HomePod|Apple Mobile Device|Recovery/) {
        gsub(/[^0-9]/, "", $NF)
        printf "0x%04X", $NF+0
        exit
      }
    }'
}

status_update() {
  echo
  grn "=== Status aktualisieren (read-only) ==="
  echo "Zeit: $(date '+%Y-%m-%d %H:%M:%S %Z')"
  echo "Gerät: $DISPLAY"
  echo "UDID: $UDID"
  echo "CoreDevice: $CORE_UUID"
  echo
  local pid
  pid="$(usb_pid || true)"
  echo "USB idProduct: ${pid:-unbekannt}"
  case "${pid:-}" in
    0x12B0) echo "Modus: BootedOS" ;;
    0x1281) echo "Modus: Recovery" ;;
    0x12AC) echo "Modus: RestoreOS" ;;
    *)      echo "Modus: nicht eindeutig" ;;
  esac
  echo
  if command -v xcrun >/dev/null 2>&1; then
    echo "--- devicectl list ---"
    xcrun devicectl list devices 2>/dev/null | grep -Ei "HomePod|AudioAccessory|$CORE_UUID|$UDID|<REDACTED_DEVICE_ID>|<REDACTED_NAME>" || \
      xcrun devicectl list devices 2>/dev/null | head -20 || true
    echo
    echo "--- details (Auszug) ---"
    xcrun devicectl device info details --device "$CORE_UUID" 2>/dev/null | \
      grep -Ei 'name:|productType|hardwareModel|udid|<REDACTED_DEVICE_ID>|osBuild|paired|tunnel|connection' | head -40 || \
      ylw "details nicht lesbar"
  else
    ylw "xcrun/devicectl nicht verfügbar"
  fi
  echo
}

ensure_enter_bin() {
  if [[ -x "$ENTER_BIN" ]]; then return 0; fi
  if [[ ! -f "$ENTER_SRC" ]]; then
    red "Quellcode fehlt: $ENTER_SRC"
    return 1
  fi
  if [[ ! -f "$MD_BIN" ]]; then
    red "MobileDevice.framework fehlt"
    return 1
  fi
  ylw "Baue enter_recovery_once …"
  clang -o "$ENTER_BIN" "$ENTER_SRC" "$MD_BIN" -framework CoreFoundation
}

recovery_start() {
  echo
  red "=== Recovery starten ==="
  ylw "WARNUNG: Sendet genau einmal AMDeviceEnterRecovery (Lockdown EnterRecovery)."
  ylw "Software-Exit ohne Finder-Restore/Update ist NICHT belegt."
  echo
  read -r -p "1/2 Tippe genau RECOVERY: " a
  [[ "$a" == "RECOVERY" ]] || { red "Abbruch."; return 1; }
  read -r -p "2/2 Nochmal RECOVERY: " b
  [[ "$b" == "RECOVERY" ]] || { red "Abbruch."; return 1; }
  ensure_enter_bin || return 1
  echo
  ylw "Sende EnterRecovery (belegter Mechanismus: enter_recovery_once send-once) …"
  "$ENTER_BIN" send-once "$UDID" || true
  echo
}

recovery_leave() {
  echo
  red "=== Recovery verlassen – Befehl noch nicht bestätigt ==="
  dim "exit_recovery_once: SetAutoBoot(true)+Reboot → RC=0, blieb Recovery."
  dim "Sicherer Rückweg bisher nur Finder Aktualisieren/Wiederherstellen (nicht verdrahtet)."
  echo
  read -r -p "Eingabe (BOOT): " x
  if [[ "$x" == "BOOT" ]]; then
    red "BOOT erkannt — Aktion verweigert (Exit nicht bestätigt)."
  else
    ylw "Keine Aktion."
  fi
}

sleep_wake_disabled() {
  echo
  ylw "Sleep/Wake: nicht belegt — kein Notification-Name, kein Befehl."
}

menu() {
  while true; do
    echo
    echo "════════════════════════════════════════"
    echo " HomePod Control Panel"
    echo "════════════════════════════════════════"
    echo "  [1] Status aktualisieren"
    echo "  [2] Recovery starten          (2× RECOVERY)"
    echo "  [3] Recovery verlassen        (DEAKTIVIERT)"
    echo "  [4] Sleep                     (DEAKTIVIERT)"
    echo "  [5] Wake                      (DEAKTIVIERT)"
    echo "  [q] Beenden"
    echo "════════════════════════════════════════"
    read -r -p "Wahl: " c
    case "$c" in
      1) status_update ;;
      2) recovery_start ;;
      3) recovery_leave ;;
      4|5) sleep_wake_disabled ;;
      q|Q) exit 0 ;;
      *) ylw "Ungültige Wahl." ;;
    esac
  done
}

load_config
menu
