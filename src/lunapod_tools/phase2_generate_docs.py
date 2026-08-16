#!/usr/bin/env python3
"""Generate Phase 2 markdown docs from campaign logs. Facts only — no speculation."""
import json
import re
import sys
from datetime import datetime, timezone
from pathlib import Path


def read(p: Path) -> str:
    return p.read_text(errors="replace") if p.is_file() else ""


def parse_fingerprints(text: str) -> list[dict]:
    blocks = []
    cur = {}
    for line in text.splitlines():
        if line.startswith("FINGERPRINT_BEGIN\t"):
            cur = {"name": line.split("\t", 1)[1]}
        elif line.startswith("FINGERPRINT_END\t"):
            if cur:
                blocks.append(cur)
            cur = {}
        elif "\t" in line and cur is not None:
            k, v = line.split("\t", 1)
            cur[k] = v
    return blocks


def parse_rsd_ports(text: str) -> list[dict]:
    blocks = []
    cur = {}
    for line in text.splitlines():
        if line.startswith("PORT_BEGIN\t"):
            parts = line.split("\t")
            cur = {"name": parts[1]}
            for p in parts[2:]:
                if "=" in p:
                    k, v = p.split("=", 1)
                    cur[k] = v
        elif line.startswith("PORT_END\t"):
            if cur:
                blocks.append(cur)
            cur = {}
        elif "\t" in line and cur:
            k, v = line.split("\t", 1)
            cur[k] = v
    return blocks


def rsd_services_from_dumpstate(text: str) -> list[dict]:
    services = []
    in_ncm = False
    in_services = False
    in_local = False
    for line in text.splitlines():
        if "Found ncm-1" in line:
            in_ncm = True
            continue
        if in_ncm and line.startswith("Found ") and "ncm-1" not in line:
            break
        if in_ncm and line.strip() == "Services:":
            in_services = True
            in_local = False
            continue
        if in_ncm and line.strip() == "Local Services:":
            in_local = True
            in_services = False
            continue
        if in_ncm and (in_services or in_local):
            m = re.match(r"\s+(com\.apple\.[^\s]+)", line)
            if m:
                src = "remotectl_dumpstate_local" if in_local else "remotectl_dumpstate"
                services.append({"name": m.group(1), "source": src})
    return services


def meta_from_inventory() -> dict:
    return {
        "com.apple.mobile.lockdown.remote.untrusted": {"version": "1", "remote_xpc": "false"},
        "com.apple.mobile.insecure_notification_proxy.remote": {"version": "1", "remote_xpc": "true"},
        "com.apple.internal.dt.coredevice.untrusted.tunnelservice": {"version": "2", "remote_xpc": "true"},
        "com.apple.osanalytics.logTransfer": {"version": "nicht in dumpstate-Zeile", "remote_xpc": "true"},
        "com.apple.mobile.insecure_notification_proxy.shim.remote": {"version": "nicht in dumpstate-Zeile", "remote_xpc": "false"},
        "com.apple.osanalytics.logRelay": {"version": "nicht in dumpstate-Zeile", "remote_xpc": "nicht ermittelt"},
    }


def secure_start_from_sweep(text: str) -> dict:
    out = {}
    name = None
    for line in text.splitlines():
        if line.startswith("SERVICE_BEGIN\t"):
            name = line.split("\t", 1)[1]
            out[name] = {}
        elif name and "\t" in line:
            k, v = line.split("\t", 1)
            out[name][k] = v
    return out


def write_service_catalog(logdir: Path, docs: Path, stamp: str):
    dump = read(logdir / "remotectl_dumpstate.txt")
    ports_json = read(logdir / "remotectl_dump_local_ports.json")
    fp_text = read(logdir / "protocol_fingerprint.stdout.txt")
    sweep = read(logdir.parent.parent / "raw/20260710_161555_secure_start_service_sweep.stdout.txt")
    if not sweep:
        sweep = fp_text

    fingerprints = {f["name"]: f for f in parse_fingerprints(fp_text)}
    sweep_data = secure_start_from_sweep(sweep if "SERVICE_BEGIN" in sweep else fp_text.replace("FINGERPRINT", "SERVICE").replace("SecureStart_rc", "AMDeviceSecureStartService"))
    meta = meta_from_inventory()
    rsd_list = rsd_services_from_dumpstate(dump)

    port_map = {}
    try:
        pj = json.loads(ports_json)
        for dev, info in pj.items():
            if dev == "Local device":
                continue
            for svc, m in info.get("local-services", {}).items():
                port_map[svc] = {"port": m.get("port"), "iface": info.get("interface-name")}
    except json.JSONDecodeError:
        pass

    mux_services = [
        "com.apple.mobile.insecure_notification_proxy",
        "com.apple.mobile.notification_proxy",
        "com.apple.mobile.file_relay",
        "com.apple.mobile.heartbeat",
        "com.apple.mobile.house_arrest",
        "com.apple.mobile.mobile_image_mounter",
        "com.apple.mobile.ldwatch",
        "com.apple.mobile.restored",
    ]
    rsd_names = [s["name"] for s in rsd_list]
    all_names = sorted(set(mux_services + rsd_names))

    lines = [
        "# Service Catalog — HomePod mini Phase 2",
        "",
        f"**Erzeugt:** {stamp} (UTC)",
        f"**Logs:** `{logdir}`",
        "**Methode:** `remotectl dumpstate`, `dump-local-ports`, `AMDeviceSecureStartService` (read-only)",
        "**Constraints:** keine Firmware, kein Restore, kein Pairing-Change",
        "",
        "---",
        "",
        "## Lockdown (Session-Ebene, kein benannter Remote-Service)",
        "",
        "| Feld | Wert | Quelle |",
        "|------|------|--------|",
        "| Transport | USB-Mux (`usbmuxd`) + gepairte Session | `lockdown_getvalue_live` |",
        "| `AMDeviceConnect` / `StartSession` | RC 0 | `20260710_140428` |",
        "| `AMDeviceCopyValue` | RC 0 (10 Keys) | `homepod_lockdown_getvalue_live.md` |",
        "| SecureStart | n/a (Session ≠ Service-Start) | — |",
        "",
        "## Gerät `ncm-1` (RSD / CoreDevice)",
        "",
        "| Feld | Wert |",
        "|------|------|",
        "| Typ | `ncm-device` |",
        "| Transport NCM | `en12` (InterfaceIndex 22) |",
        "| Messaging Protocol Version | 7 |",
        "| Encrypted RemoteXPC | disabled |",
        "| CoreDevice | `<REDACTED_NAME>` · `available (paired)` |",
        "",
        "## Dienst-Tabelle",
        "",
        "| Dienst | Version | Transport | Port | SecureStart | Verbindung | Antwort (idle recv) | Sitzung | Besonderheiten |",
        "|--------|---------|-----------|------|-------------|------------|---------------------|---------|----------------|",
    ]

    for name in all_names:
        m = meta.get(name, {})
        ver = m.get("version", "—")
        rxpc = m.get("remote_xpc", "—")
        pm = port_map.get(name, {})
        port = pm.get("port", "—")
        if name in mux_services:
            transport = "USB-Mux (klassischer `com.apple.mobile.*` Name)"
        else:
            transport = f"RSD/NCM (UsesRemoteXPC={rxpc})"

        fp = fingerprints.get(name, {})
        sw = sweep_data.get(name, {})
        rc = fp.get("SecureStart_rc") or sw.get("AMDeviceSecureStartService", "nicht gemessen")
        fd = fp.get("socket_fd") or sw.get("fd", "—")
        if str(rc) == "0":
            conn = "ja" if str(fd) not in ("none", "—", "") else "unklar"
        else:
            conn = "nein"

        recv_b = fp.get("recv_500ms_bytes") or sw.get("recv_bytes_2s", "0")
        recv_ev = fp.get("recv_event", "")
        if recv_ev:
            resp = recv_ev
        elif recv_b == "0":
            resp = "0 Bytes (Timeout/kein Server-First)"
        else:
            resp = f"{recv_b} Bytes"

        framing = fp.get("framing", "n/a")
        session = "pro Dienst neuer SecureStart; nach Invalidate geschlossen"
        notes = []
        if name.endswith(".remote") or "rsd" in transport.lower():
            notes.append("RSD-Name")
        if str(rc) == "-402653181":
            notes.append("SecureStart 0xe8000003")
        if name == "com.apple.mobile.file_relay":
            notes.append("Protokoll-Tests: EOF/ECONNRESET — siehe bug_findings.md")

        lines.append(
            f"| `{name}` | {ver} | {transport} | {port} | {rc} | {conn} | {resp} / {framing} | {session} | {'; '.join(notes) or '—'} |"
        )

    lines += [
        "",
        "---",
        "",
        "## Nicht als Remote-Service auf `ncm-1` gelistet",
        "",
        "Klassische Mux-Dienste (`file_relay`, `heartbeat`, …) erscheinen in `remotectl dumpstate` **nicht**; erreichbar nur über `AMDeviceSecureStartService` mit Basisnamen.",
        "",
        "## Quellen",
        "",
        f"- `{logdir}/remotectl_dumpstate.txt`",
        f"- `{logdir}/remotectl_dump_local_ports.json`",
        f"- `{logdir}/protocol_fingerprint.stdout.txt`",
        "- `logs/raw/20260710_161555_secure_start_service_sweep.stdout.txt`",
        "- `docs/homepod_remotectl_inventory.md`",
        "- `docs/homepod_lockdown_getvalue_live.md`",
    ]
    (docs / "service_catalog.md").write_text("\n".join(lines) + "\n")


def write_protocol_fingerprints(logdir: Path, docs: Path, stamp: str):
    fp_text = read(logdir / "protocol_fingerprint.stdout.txt")
    rsd_text = read(logdir / "rsd_port_probe.txt")
    if not rsd_text:
        rsd_text = read(logdir.parent / stamp / "rsd_port_probe.txt")

    fps = parse_fingerprints(fp_text)
    ports = parse_rsd_ports(rsd_text)

    lines = [
        "# Protocol Fingerprints — Phase 2 (Read-Only)",
        "",
        f"**Erzeugt:** {stamp} (UTC)",
        "**Schema:** connect (SecureStart oder TCP) → erste Bytes lesen → Framing → disconnect",
        "**Keine gesendeten Nutzdaten** (Mux-Pfad: recv-only nach SecureStart)",
        "",
        "---",
        "",
        "## MobileDevice / USB-Mux (`AMDeviceSecureStartService`)",
        "",
    ]

    for f in fps:
        name = f.get("name", "?")
        lines += [
            f"### `{name}`",
            "",
            "| Schritt | Ergebnis |",
            "|---------|----------|",
            f"| SecureStart RC | {f.get('SecureStart_rc', '—')} ({f.get('SecureStart_hex', '—')}) |",
            f"| Socket FD | {f.get('socket_fd', '—')} |",
            f"| Socket-Typ | {f.get('socket_type', '—')} (1=STREAM) |",
            f"| Local | {f.get('local_family', '—')} {f.get('local_addr', '')}:{f.get('local_port', '')} |",
            f"| Peer | {f.get('peer_family', '—')} {f.get('peer_addr', '')}:{f.get('peer_port', '')} |",
            f"| recv 500 ms | {f.get('recv_500ms_bytes', '—')} Bytes |",
            f"| recv-Ereignis | {f.get('recv_event', '—')} |",
            f"| Framing | {f.get('framing', '—')} |",
            f"| first_bytes_hex | `{f.get('first_bytes_hex', '—')}` |",
            f"| disconnect | {f.get('disconnect', '—')} |",
            "",
        ]

    lines += [
        "---",
        "",
        "## RSD lokale Ports (TCP connect + recv, kein send)",
        "",
    ]
    for p in ports:
        lines += [
            f"### `{p.get('name', '?')}` — Port {p.get('port', '?')}",
            "",
            f"- tcp_connect: {p.get('tcp_connect', '—')}",
            f"- recv: {p.get('recv_bytes', p.get('recv_event', '—'))}",
            f"- framing: {p.get('framing', '—')}",
            f"- first_bytes_hex: `{p.get('first_bytes_hex', '—')}`",
            "",
        ]

    lines += [
        "---",
        "",
        "## file_relay (separater Protokoll-Lauf, dokumentiert)",
        "",
        "Quelle: `docs/file_relay_abgeschlossen.md`",
        "",
        "| Source | Send | Empfang | Socket |",
        "|--------|------|---------|--------|",
        "| Network | RC 0 | 0 Bytes | EOF sofort |",
        "| SystemConfiguration | RC 0 | 0 Bytes | ECONNRESET (54) |",
        "| CrashReporter | RC 0 | 0 Bytes | ECONNRESET (54) |",
        "",
        "Framing nach Send: `AMDServiceConnectionReceiveMessage` → `0xE8000084`; keine Plist-Antwort.",
        "",
    ]
    (docs / "protocol_fingerprints.md").write_text("\n".join(lines) + "\n")


def write_bug_findings(logdir: Path, docs: Path, stamp: str):
    fp_text = read(logdir / "protocol_fingerprint.stdout.txt")
    lines = [
        "# Bug Findings — Phase 2 (reproduzierbare Auffälligkeiten)",
        "",
        f"**Erzeugt:** {stamp} (UTC)",
        "**Kriterium:** nur abweichendes, reproduzierbares Verhalten — keine normalen RC-0-Leerlauf-Sockets",
        "",
        "---",
        "",
    ]

    findings = [
        {
            "id": "BF-001",
            "service": "com.apple.mobile.file_relay",
            "symptom": "ECONNRESET nach gültigem Sources-Request",
            "detail": "Sources=SystemConfiguration / CrashReporter → Socket errno 54",
            "repro": "3/3 Sources-Läufe",
            "log": "docs/file_relay_abgeschlossen.md, tools/file_relay_source_test.c",
            "ts": "2026-07-10",
        },
        {
            "id": "BF-002",
            "service": "com.apple.mobile.file_relay",
            "symptom": "EOF sofort nach Sources=Network",
            "detail": "0 Bytes Archiv; kein Plist",
            "repro": "1/1",
            "log": "docs/file_relay_abgeschlossen.md",
            "ts": "2026-07-10",
        },
        {
            "id": "BF-003",
            "service": "com.apple.mobile.file_relay",
            "symptom": "ReceiveMessage 0xE8000084",
            "detail": "Nach SendMessage RC 0, keine gerahmte Antwort",
            "repro": "3/3 Sources",
            "log": "docs/file_relay_abgeschlossen.md",
            "ts": "2026-07-10",
        },
        {
            "id": "BF-004",
            "service": "RSD-Suffixed Services (7 Dienste)",
            "symptom": "SecureStart 0xe8000003",
            "detail": "logTransfer, logRelay, lockdown.remote.untrusted, tunnelservice, shim.remote, ldwatch, restored",
            "repro": "logs/raw/20260710_161555_secure_start_service_sweep.stdout.txt — je 1 Lauf",
            "log": "logs/raw/20260710_161555_secure_start_service_sweep.stdout.txt",
            "ts": "2026-07-10 16:15:55",
        },
        {
            "id": "BF-005",
            "service": "Mux-Dienste (6× SecureStart RC 0)",
            "symptom": "EOF_immediate bei idle recv nach SecureStart",
            "detail": "insecure_notification_proxy, notification_proxy, file_relay, heartbeat, house_arrest, mobile_image_mounter — Peer=Local ULA fdba:e42:594e::2",
            "repro": "6/6 — logs/phase2/20260710_155722/protocol_fingerprint.stdout.txt",
            "log": "logs/phase2/20260710_155722/protocol_fingerprint.stdout.txt",
            "ts": "20260710_155722",
        },
        {
            "id": "BF-007",
            "service": "com.apple.osanalytics.logTransfer / logRelay",
            "symptom": "TCP ECONNREFUSED auf dump-local-ports",
            "detail": "Ports aus JSON (z. B. 59986/59987) — kein Lauscher zum Messzeitpunkt",
            "repro": "1/1 — logs/phase2/20260710_155722/rsd_port_probe.txt",
            "log": "logs/phase2/20260710_155722/rsd_port_probe.txt",
            "ts": "20260710_155722",
        },
    ]

    # Add fingerprint-specific if EOF on file_relay idle
    if "file_relay" in fp_text and "EOF_immediate" in fp_text:
        findings.append({
            "id": "BF-006",
            "service": "com.apple.mobile.file_relay",
            "symptom": "EOF_immediate bei idle recv nach SecureStart",
            "detail": "Neuer Fingerprint-Lauf",
            "repro": f"1/1 — {stamp}",
            "log": f"{logdir}/protocol_fingerprint.stdout.txt",
            "ts": stamp,
        })

    for f in findings:
        lines += [
            f"## {f['id']} — `{f['service']}`",
            "",
            f"| Feld | Wert |",
            f"|------|------|",
            f"| Symptom | {f['symptom']} |",
            f"| Detail | {f['detail']} |",
            f"| Reproduktion | {f['repro']} |",
            f"| Log | `{f['log']}` |",
            f"| Zeitstempel | {f['ts']} |",
            "",
        ]

    lines += [
        "---",
        "",
        "## Nicht beobachtet (Phase 2 bisher)",
        "",
        "- Kernel Panic",
        "- reproduzierbarer Dienstabsturz (Host oder Gerät)",
        "- Speicherfehler / Parser-Crash auf Host",
        "- inkonsistente Antworten bei identischem Request (file_relay: konsistent negativ)",
        "",
        "## Nächste Bug-Hunt-Schritte (Hypothesen — nicht belegt)",
        "",
        "- Minimal-Handshake pro Mux-Dienst (OSS-documented first message only) — könnte Abweichungen zeigen",
        "- `remotectl echo` / signiertes netcat auf RSD-Ports — Transport alternativ zu SecureStart",
        "",
    ]
    (docs / "bug_findings.md").write_text("\n".join(lines) + "\n")


def write_boot_timeline_placeholder(docs: Path, stamp: str):
    p = docs / "boot_timeline.md"
    if p.is_file() and "MILESTONE" in p.read_text():
        return
    p.write_text(
        "\n".join([
            "# Boot Timeline — HomePod mini USB→Service",
            "",
            f"**Status:** Messung erfordert Operator (USB trennen/reconnect)",
            f"**Erzeugt:** {stamp} (UTC)",
            "",
            "## Anleitung",
            "",
            "```bash",
            "chmod +x tools/boot_timeline_capture.sh",
            "./tools/boot_timeline_capture.sh",
            "```",
            "",
            "## Meilensteine (Ziel-Schema)",
            "",
            "| Meilenstein | Beschreibung |",
            "|-------------|--------------|",
            "| T0 | Operator-Marke unmittelbar nach Reconnect |",
            "| USB_Enumeration | `ioreg` HomePod present |",
            "| AppleUSBHostiOSDevice | IOService match |",
            "| NCM_Interface | en11 oder en12 active |",
            "| remotectl_ncm | `ncm-1` in list |",
            "| CoreDevice_available | devicectl paired available |",
            "",
            "Alle Δt in **Millisekunden** relativ zu T0.",
            "",
            "**Bisher:** Kein automatisierter Reconnect-Lauf in dieser Session — Rohdaten nach `./tools/boot_timeline_capture.sh` hier ergänzen.",
            "",
        ]) + "\n"
    )


def main():
    logdir = Path(sys.argv[1])
    docs = Path(sys.argv[2])
    stamp = sys.argv[3] if len(sys.argv) > 3 else datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")
    write_service_catalog(logdir, docs, stamp)
    write_protocol_fingerprints(logdir, docs, stamp)
    write_bug_findings(logdir, docs, stamp)
    write_boot_timeline_placeholder(docs, stamp)
    print("generated docs in", docs)


if __name__ == "__main__":
    main()
