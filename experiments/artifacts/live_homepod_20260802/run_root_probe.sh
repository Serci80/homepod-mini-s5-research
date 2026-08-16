#!/bin/bash
# Root open-matrix for HomePod UVDM — run in Terminal:
#   sudo artifacts/live_homepod_20260802/run_root_probe.sh
set -euo pipefail
DIR="$(cd "$(dirname "$0")" && pwd)"
echo "uid=$(id -u) euid=$(id -u)" | tee "$DIR/run_root.txt"
"$DIR/live_probe" --plugin 2>&1 | tee -a "$DIR/run_root.txt"
WRITE_TEST="$(cd "$DIR/.." && pwd)/uvdm_live_test/uvdm_write_test"
if [ -x "$WRITE_TEST" ]; then
  "$WRITE_TEST" --write 2>&1 | tee "$DIR/run_root_write.txt" || true
fi
