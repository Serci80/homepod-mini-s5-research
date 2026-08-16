#!/bin/zsh
# Runs outside Cursor sandbox — verifies mobile tooling.
set -e
LOG="/Users/<USER>/Desktop/HomePod_Recovery_Research/evidence/runs/20260716_182847_H_IPSW1_full/tooling_verify_usbmux.txt"
{
  echo "utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "cwd=$PWD"
  source "/Users/<USER>/Desktop/HomePod_Recovery_Research/tools/env_mobile.sh"
  echo "python=$(command -v python3)"
  python3 -V
  echo "pymobiledevice3=$(command -v pymobiledevice3)"
  pymobiledevice3 version 2>&1 | tail -1
  echo "=== usbmux list ==="
  pymobiledevice3 usbmux list 2>&1
  echo "exit=$?"
} >"$LOG" 2>&1
echo "wrote $LOG"
