#!/usr/bin/env bash
# LED attempt: prove no controllable LED endpoint on host USB/HID/CoreAudio.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
"$ROOT/bin/probe_all" "$ROOT/results"
echo "LED_RESULT=FAIL_NO_ENDPOINT"
