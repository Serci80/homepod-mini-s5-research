#!/usr/bin/env python3
"""Offline: compare 24K157 (bench) vs HomeAccessory 24V553 for debug/dev surfaces — no flash."""
from __future__ import annotations

import json
import re
import zipfile
from datetime import datetime, timezone
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
OUT = Path(__file__).resolve().parent / "no_pico_runs"

IPSW_BENCH = Path.home() / (
    "Library/Group Containers/K36BKF7T3D.group.com.apple.configurator/"
    "Library/Caches/Firmware/AudioAccessory5,1_27.2.1_24K157_Restore.ipsw"
)
IPSW_OTHER = Path.home() / "Downloads/HomeAccessory17,1,HomeAccessory17,2_27.2.1_24V553_Restore.ipsw"
EXTRACT_BENCH = Path(__file__).resolve().parent / "apple_reference_runs/ipsw_24K157_extract"

NEEDLES = re.compile(
    rb"debugserver|lldb|amfi.*develop|developer.?mode|get-task-allow|"
    rb"task_for_pid|springboard.*launch|FrontBoard.*launch|"
    rb"com\.apple\.frontboard|spawnexecutable|installroot",
    re.I,
)


def scan_zip_member(zf: zipfile.ZipFile, name: str, limit: int = 400_000) -> list[str]:
    try:
        data = zf.read(name)[:limit]
    except Exception:
        return []
    return [m.group(0).decode("utf-8", errors="replace")[:80] for m in NEEDLES.finditer(data)]


def bench_from_extract() -> dict:
    rows = []
    if not EXTRACT_BENCH.is_dir():
        return {"error": "no_extract"}
    for path in list(EXTRACT_BENCH.rglob("*.entitlements"))[:40]:
        try:
            text = path.read_text(errors="replace")
            if NEEDLES.search(text.encode()):
                rows.append({"path": str(path.relative_to(EXTRACT_BENCH)), "hits": len(NEEDLES.findall(text.encode()))})
        except Exception:
            pass
    # SoundBoard + Demo policy
    sb = EXTRACT_BENCH / "24K157__AudioAccessory5,1/System/Library/CoreServices/SoundBoard.app"
    demo = EXTRACT_BENCH / "24K157__AudioAccessory5,1/System/Library/CoreServices/HomePodCannedDemo.app"
    return {"entitlement_hits": rows[:25], "soundboard_present": sb.is_dir(), "demo_present": demo.is_dir()}


def ipsw_manifest(ipsw: Path) -> dict:
    if not ipsw.is_file():
        return {"missing": str(ipsw)}
    out = {"path": str(ipsw), "size_gb": round(ipsw.stat().st_size / 1e9, 2), "sample_hits": []}
    with zipfile.ZipFile(ipsw) as zf:
        out["build_manifest_member"] = any(n.endswith("BuildManifest.plist") for n in zf.namelist())
        for name in [n for n in zf.namelist() if n.endswith((".plist", ".trustcache"))][:30]:
            hits = scan_zip_member(zf, name)
            if hits:
                out["sample_hits"].append({"member": name, "hits": hits[:8]})
    return out


def main() -> int:
    stamp = datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")
    report = {
        "schema": "luna.firmware_debug_surface_compare.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "bench_ipsw": ipsw_manifest(IPSW_BENCH),
        "other_ipsw": ipsw_manifest(IPSW_OTHER),
        "bench_extract": bench_from_extract(),
        "hardware_compat_note": (
            "24V553 targets HomeAccessory17,x (t8140 class) — not plug-compatible with AudioAccessory5,1; "
            "use only for policy/trustcache patterns, not direct flash."
        ),
    }
    path = OUT / f"firmware_debug_{stamp}.json"
    OUT.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(report, indent=2), encoding="utf-8")
    md = OUT / "FIRMWARE_DEBUG_SURFACE.md"
    md.write_text(
        "\n".join(
            [
                f"# Firmware Debug Surface — {stamp}",
                "",
                f"- Bench IPSW: `{IPSW_BENCH}` exists={IPSW_BENCH.is_file()}",
                f"- Other IPSW: `{IPSW_OTHER}` exists={IPSW_OTHER.is_file()}",
                f"- Entitlement rows in extract: {len(report['bench_extract'].get('entitlement_hits', []))}",
                "",
                report["hardware_compat_note"],
                "",
                f"JSON: `{path}`",
            ]
        )
        + "\n",
        encoding="utf-8",
    )
    print(json.dumps({"wrote": str(path)}))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())