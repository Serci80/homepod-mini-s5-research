# Phase 2 — Archiv & Evidenzindex (ZWERG 5)

**Datum:** 2026-07-10  
**Kampagne:** `20260710_155722`  
**Regel:** Messung → Rohdaten → Log → Zeitstempel → Reproduzierbarkeit

---

## Statusübersicht

| Zwerg | Artefakt | Status |
|-------|----------|--------|
| 1 Service Cartographer | `docs/service_catalog.md` | erledigt |
| 2 Protocol Fingerprinter | `docs/protocol_fingerprints.md` | erledigt |
| 3 Bug Hunter | `docs/bug_findings.md` | erledigt (7 Funde) |
| 4 Boot Timeline | `docs/boot_timeline.md` | **offen** — Operator-Lauf nötig |
| 5 Archivar | dieses Dokument | laufend |

**Hulk (USB-Sweep):** Standby — siehe `docs/homepod_dfu_hulk_sweep.md`

---

## Rohdaten-Index

| Zeitstempel | Pfad | Inhalt |
|-------------|------|--------|
| `20260710_155722` | `logs/phase2/20260710_155722/` | Phase-2-Kampagne komplett |
| `20260710_155722` | `.../protocol_fingerprint.stdout.txt` | 14 Dienste fingerprinted |
| `20260710_155722` | `.../remotectl_dumpstate.txt` | ncm-1 Services + Properties |
| `20260710_155722` | `.../remotectl_dump_local_ports.json` | logTransfer/logRelay Ports |
| `20260710_155722` | `.../rsd_port_probe.txt` | TCP ECONNREFUSED |
| `20260710_161555` | `logs/raw/20260710_161555_secure_start_service_sweep.stdout.txt` | SecureStart 13 Dienste |
| `20260710_140428` | `docs/homepod_lockdown_getvalue_live.md` | Lockdown Session |
| `20260710_*` | `docs/file_relay_abgeschlossen.md` | file_relay Anomalien |

---

## Werkzeuge

| Skript | Zweck |
|--------|-------|
| `tools/run_phase2_campaign.sh` | Orchestrator Zwerg 1–3 |
| `tools/phase2_protocol_fingerprint` | Mux-Fingerprint (recv-only) |
| `tools/phase2_rsd_port_probe.sh` | RSD-Port TCP probe |
| `tools/boot_timeline_capture.sh` | Zwerg 4 (manuell) |
| `tools/phase2_generate_docs.py` | Markdown aus Logs |

```bash
cd /Users/<USER>/Desktop/LunaPod_Export
./tools/run_phase2_campaign.sh
./tools/boot_timeline_capture.sh   # USB trennen/reconnect
```

---

## Reproduzierbarkeit

| Erkenntnis | Repro | Befehl |
|------------|-------|--------|
| Mux EOF_immediate | 6/6 | `./tools/phase2_protocol_fingerprint` |
| RSD SecureStart 0xe8000003 | 7/7 | Sweep oder Fingerprint |
| file_relay ECONNRESET | 3/3 | `tools/file_relay_source_test.c` |
| RSD Port ECONNREFUSED | 1/1 | `./tools/phase2_rsd_port_probe.sh` |

---

## Arbeitsregel (Phase 2)

Fragestellung: **Welcher Dienst verhält sich reproduzierbar anders als von Apple vorgesehen?**

Nicht: Root/DFU erzwingen via USB-Reset-Matrix.

Hypothesen nur mit Label **Hypothese** (siehe `bug_findings.md`).
