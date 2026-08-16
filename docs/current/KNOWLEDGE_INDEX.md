# Wissensbibliothek — Index

**Primärrepo:** `HomePod_Recovery_Research`  
**Charta:** `docs/SERCI_CHARTER.md`  
**Plan:** `docs/RESEARCH_PLAN.md`  
**Master-Forensik (Stand 2026-08-05):** `docs/HOMEPOD_FORENSIC_MASTER_REPORT_001.md`  
**Onboarding / Vollbericht (älter):** `docs/RESEARCH_REPORT_FULL.md` (Stand 2026-07-22)

## Kanonische Erkenntnisstränge

| Strang | Einstieg | Status |
|--------|----------|--------|
| USB↔RTSP-Gate | `docs/DECISION_CHAIN_RTSP_7000.md` | ✔ Phänomen; HostAttached=NCM (1g) |
| Pflichtmatrix | `docs/PFLICHTMATRIX.md` | #1–#26 weitgehend DONE |
| Consumer-DFU | `docs/H_DFU4_CONSUMER_DFU.md` | ✔ Soft+Restore negativ |
| PortDFU/UARP | `xref_dfu1_entry/portdfu/CONCLUSION.md` | ✔ PID `0xF014` ≠ `0x1227`; HomePod-IPSW ohne Ace3 |
| SecureROM-Entry b520 | `xref_dfu1_entry/securerom/CONCLUSION.md` | ✔ Baum; Force=MRE/SWD; Consumer unterhalb ROM |
| **USB-Zustandsreferenz** | `docs/H-BOOT-004_USB_STATE_REFERENCE.md` | ✔ `0x12B0`/`0x1281`/`0x12AC` experimentell; `0x1227` NEIN |
| **BootedOS Observation** | `docs/H-BOOT-014_BOOTEDOS_OBSERVATION.md` | ✔ 2026-07-22: Interfaces Mux+Dual-NCM, CoreDevice booted, Lockdown OK; `system_profiler` leer |
| **RP2350 Research Platform** | `H-BOOT-007`…`009` · `H-BOOT-011`…`013` · `research_tool/` | ✔ UF2; Power-Pfad; Injector-Architektur validiert; HW-Flash/Device-Test offen |
| **RestoreOS-Tiefenanalyse** | `docs/H-BOOT-006_RESTOREOS.md` | ✔ Zustandsmaschine, USB-Gaps, Host ASR/Ramrod, Error 9 |
| **Software-Track** | `docs/SOFTWARE_TRACK.md` + `SOFTWARE_TRACK_EXEC_20260718.md` | ✔ Pads PID-Negativ; DDI-Mount FAIL; MRE absent; Probe-Tool |
| usbliter8 ARCH-1 + HomePod-Gate | `vendor/usbliter8_arch1/` | ✔ `HOMEPOD_TARGET`; Gate-Tool `tools/homepod_dfu_gate_check.py` |
| Syslog live | `20260716_202957_syslog_diagnose` | ✔ Relays da, Stream tot — Track zu |
| IPSW Device-Policy | `…/H_IPSW1_full/` + `xref_1b`…`1k/` | ✔ tvairplayd; `disableAdvertiser` API; Caller ❓ |
| usbliter8 / Host-HW | `docs/USBLITER8_PROPERTY_MATRIX.md` | ✔ ARCH-1 API End-to-End; Desk-DFU BLOCKED |
| Alt-Backend Contract | `docs/USBLITER8_ALT_BACKEND_CONTRACT.md` | ✔ Spec |
| Inventar Mac | Agent-Scan 2026-07-16 | siehe Forschungsplan §Hardware |
| DarkSword-Analysis (extern) | `docs/DARKSWORD_ANALYSIS_REPORT.md` + `vendor/DarkSword-Analysis/` | ✔ iPhone Full-Chain Doku; **0** USB/Boot/HomePod-Treffer; HRT-irrelevant außer XNU/PAC-Hintergrund |

## Nicht wiederholen
Power-A/B, Soft-DFU-Watch, Finder-Restore-DFU, #8–#11 Soft-Hebel, PutIntoDFU — siehe `MATRIX_CONTINUATION.md`.

## BLOCKED (fehlende Hardware)
| ID | Braucht | Alternativ |
|----|---------|------------|
| H-PROP-1 Fremdhost | Nicht-Mac USB-Host | Analyse/RE fortsetzen |
| usbliter8 Live | DFU `0x1227` + RP-Board | ARCH-1 nur Code |
| Desk-DFU Regression | Beliebiges Apple-DFU `0x1227` | Fake-DFU Contract ✔ |
| MRE/SWD DFU | Factory-HW | dokumentiert ❓ |

## Nächster Erkenntnisgewinn (ohne neues Live-A/B)
1. **SYNTHESIS ✔:** Mac-USB→Writer = SMC/`HPAInsufficientPower`→`enableAirPlay` (Mini ein USB-C). Live-Log soft-BLOCKED ohne Tooling.  
2. H-IPSW-1r/1q/1p/1o ✔ — Negativ: HostAttached, stopServer, Iface-Bind
2. Optional: Log `AirPlay enabled:` bei Power→Mac (Prefs-Hypothese testen)
3. Bei Desk-DFU-Gerät: ARCH-1 flashen
