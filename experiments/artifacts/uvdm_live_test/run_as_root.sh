#!/bin/bash
set -euo pipefail
DIR="$(cd "$(dirname "$0")" && pwd)"
echo "Running UVDM write test as root..."
"$DIR/uvdm_write_test" --write | tee "$DIR/write_test_root.txt"
echo "Exit: $?"
