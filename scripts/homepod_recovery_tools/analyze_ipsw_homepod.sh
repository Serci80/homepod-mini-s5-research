#!/usr/bin/env bash
# analyze_ipsw_homepod.sh — H-IPSW toolkit (analysis only, no device)
# Usage: ./tools/analyze_ipsw_homepod.sh [/path/to/AudioAccessory*.ipsw]
set -euo pipefail
PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:${PATH:-}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
IPSW="${1:-$HOME/Downloads/AudioAccessory5,1_26.5_23L471_Restore.ipsw}"
[[ -f "$IPSW" ]] || { echo "missing IPSW: $IPSW"; exit 1; }
command -v ipsw >/dev/null || { echo "need: brew install ipsw"; exit 1; }

TS="$(date +%Y%m%d_%H%M%S)"
OUT="$ROOT/evidence/runs/${TS}_H_IPSW_tool"
mkdir -p "$OUT"/{strings/binaries,plists,ipsw_tool}
echo "$OUT" >"$ROOT/evidence/runs/LATEST_H_IPSW_TOOL.txt"

echo "[1] kernel extract"
ipsw extract --kernel -o "$OUT/ipsw_tool" "$IPSW"

echo "[2] key userland files"
ipsw extract --files --pattern '.*(usr/libexec/airplayd|usr/libexec/tvairplayd|Support/mediaremoted|com\.apple\.airplayd\.plist|com\.apple\.mediaremoted\.plist)$' \
  -o "$OUT/ipsw_tool/fs" "$IPSW" || true

echo "[3] dyld + AirPlayReceiver"
ipsw extract --dyld -o "$OUT/ipsw_tool/dyld" "$IPSW"
DSC="$(find "$OUT/ipsw_tool/dyld" -name 'dyld_shared_cache_arm64e' -type f | head -1)"
mkdir -p "$OUT/ipsw_tool/dylibs"
if [[ -n "$DSC" ]]; then
  ipsw dyld extract "$DSC" '/System/Library/PrivateFrameworks/AirPlayReceiver.framework/AirPlayReceiver' -o "$OUT/ipsw_tool/dylibs" || true
  ipsw dyld extract "$DSC" '/System/Library/PrivateFrameworks/MediaRemote.framework/MediaRemote' -o "$OUT/ipsw_tool/dylibs" || true
fi

echo "[4] strings + keyword report"
python3 - "$OUT" <<'PY'
from pathlib import Path
import subprocess, re
out = Path(__file__) if False else Path(__import__('sys').argv[1])
kw = re.compile(
    r"HostAttached|TrustedHost|ExternalConnected|UsbPower|isUsingWired|WiredEthernet|"
    r"homepodDemo|DemoMode|listeningPort|receiverPort|AirTunes|RTSP|7000|IOUSB|usbmux",
    re.I,
)
bins = list((out/"ipsw_tool").rglob("*"))
report = []
for b in bins:
    if not b.is_file() or b.stat().st_size < 1000:
        continue
    if b.suffix in {".plist", ".txt", ".log", ".md", ".symbols", ".atlas"}:
        continue
    # skip huge dyld slices except extracted dylibs
    if "dyld_shared_cache" in b.name and "dylibs" not in str(b):
        continue
    try:
        raw = subprocess.check_output(["strings", "-a", str(b)], text=True, errors="ignore")
    except Exception:
        continue
    hits = [ln for ln in raw.splitlines() if kw.search(ln)]
    if not hits:
        continue
    dest = out/"strings/binaries"/f"{b.name}.strings.txt"
    dest.write_text(raw)
    report.append(f"# {b.name}\npath: {b}\nhits: {len(hits)}\n")
    for ln in hits[:60]:
        report.append(f"    {ln[:240]}\n")
    report.append("\n")
(out/"KEYWORD_REPORT.md").write_text("".join(report) if report else "(no hits)\n")
print("wrote", out/"KEYWORD_REPORT.md")
PY

echo "OUT=$OUT"
