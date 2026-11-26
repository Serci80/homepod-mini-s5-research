#!/usr/bin/env python3
"""
H-IX-PROFILE: InstallCoordination with embedded.mobileprovision bytes in ProvisioningProfiles.
New vs prior runs that sent ProvisioningProfiles: [].
"""
from __future__ import annotations

import asyncio
import json
import plistlib
import subprocess
import tempfile
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.remote.xpc_message import FileTransferType, XpcUInt64Type
from pymobiledevice3.services.install_coordination_proxy import (
    PROTOCOL_VERSION,
    REQUEST_TYPE_INSTALL,
    REQUEST_VERSION,
    InstallCoordinationProxyService,
)
from pymobiledevice3.tunneld.api import get_tunneld_devices

UDID = "00008006-001C83020C03402E"
TUNNEL = ("127.0.0.1", 49151)
APP = Path(__file__).resolve().parent / "minimal_probe_app" / "LunaProbe.app"
PROFILE_ROOT = Path.home() / "Library/Developer/Xcode/UserData/Provisioning Profiles"
OUT = Path(__file__).resolve().parent / "first_code_runs"


def zip_app_to_bytes(app: Path) -> bytes:
    import zipfile
    import io

    buf = io.BytesIO()
    with zipfile.ZipFile(buf, "w", zipfile.ZIP_DEFLATED) as zf:
        for f in app.rglob("*"):
            if f.is_file():
                zf.write(f, f.relative_to(app.parent))
    return buf.getvalue()


def pick_ios_profile_for_udid() -> tuple[bytes | None, dict]:
    for p in PROFILE_ROOT.glob("*.mobileprovision"):
        proc = subprocess.run(["security", "cms", "-D", "-i", str(p)], capture_output=True)
        if proc.returncode:
            continue
        pl = plistlib.loads(proc.stdout)
        devs = pl.get("ProvisionedDevices") or []
        if UDID not in devs:
            continue
        plats = [str(x).lower() for x in (pl.get("Platform") or [])]
        if any("ios" in x or "xr" in x or "vision" in x for x in plats):
            return p.read_bytes(), {"name": pl.get("Name"), "platforms": pl.get("Platform"), "uuid": pl.get("UUID")}
    return None, {}


async def attempt(profile_bytes: bytes | None, meta: dict) -> dict:
    payload = zip_app_to_bytes(APP)
    bundle = "com.luna.processwatch01"
    transfer_id = 1
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next(r for r in rsds if r.udid == UDID)
    row = {
        "bundle": bundle,
        "payload_bytes": len(payload),
        "profile_meta": meta,
        "had_profile": bool(profile_bytes),
    }
    profiles_field = [profile_bytes] if profile_bytes else []
    try:
        async with InstallCoordinationProxyService(rsd) as ic:
            conn = ic.service
            req = {
                "RequestVersion": XpcUInt64Type(REQUEST_VERSION),
                "ProtocolVersion": XpcUInt64Type(PROTOCOL_VERSION),
                "RequestType": XpcUInt64Type(REQUEST_TYPE_INSTALL),
                "AssetSize": XpcUInt64Type(len(payload)),
                "AssetStreamFD": FileTransferType(transfer_size=len(payload), transfer_id=transfer_id),
                "RemoteInstallOptions": {
                    "BundleID": bundle,
                    "LocalizedName": "LunaProbe",
                    "InstallMode": XpcUInt64Type(0),
                    "Importance": XpcUInt64Type(1),
                    "InstallableType": XpcUInt64Type(0),
                    "StoreMetadata": {},
                    "SINFData": b"",
                    "ProvisioningProfiles": profiles_field,
                },
            }
            await conn.send_request(req)
            await conn.send_file_transfer(transfer_id, payload)
            responses = []
            for _ in range(40):
                try:
                    msg = await asyncio.wait_for(conn.receive_response(), timeout=30)
                except asyncio.TimeoutError:
                    row["timeout"] = True
                    break
                responses.append(msg)
                if msg.get("Success") is True:
                    row["success"] = True
                    break
                if msg.get("ErrorData"):
                    row["error_hex_prefix"] = bytes(msg["ErrorData"])[:120].hex()
                    try:
                        pl = plistlib.loads(bytes(msg["ErrorData"]))
                        row["error_plist"] = pl
                    except Exception:
                        pass
                    if msg.get("Success") is False:
                        break
            row["response_count"] = len(responses)
            row["responses_tail"] = responses[-3:]
    finally:
        await rsd.close()
    return row


async def main() -> int:
    prof, meta = pick_ios_profile_for_udid()
    report = {
        "schema": "luna.ix_provisioning_payload.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "own_code_executed": "NEIN",
        "epistemik": {
            "hypothesis": "IX ProvisioningProfiles[] may parse profile before MIS devicectl path",
            "beobachtung_prior": "ProvisioningProfiles: [] in install_attempt_20261126_111203",
        },
        "attempt_with_profile": await attempt(prof, meta),
    }
    stamp = datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")
    path = OUT / f"ix_profile_payload_{stamp}.json"

    def default(o):
        if isinstance(o, bytes):
            return o[:64].hex() + "…"
        return str(o)

    path.write_text(json.dumps(report, indent=2, default=default), encoding="utf-8")
    print(json.dumps({"wrote": str(path), "success": report["attempt_with_profile"].get("success")}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(asyncio.run(main()))