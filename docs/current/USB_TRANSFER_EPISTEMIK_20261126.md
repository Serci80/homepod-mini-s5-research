# USB-Übertragung — Epistemik (2-GB-Legende vs. Befunde)

**Quellen:** Externe SSD `Install macOS Monterey/.../HomePod_Recovery_Research` (lesend 2026-11-26); Bench-Läufe `restored_probe_*`, `t8006_restoreos_boot_001_attempt3`.

## Was **nicht** belegt ist

| These | Status |
|-------|--------|
| Gemessene Abbruchgrenze bei **2 GB** / 2 147 483 648 B | **Widerlegt als dokumentiert** — in Archiv **kein** reproduzierbarer 2-GB-Abbruch |
| `transferData` (Aug 2026) = großer USB-Transfer | **Missverständnis** — I²C/CD3217, nicht USB-Bulk |

## Archiv (SSD) — relevante Fakten

- **iBSS ~1,12 MB** in **2048-B-Paketen** → DFU→Recovery (~3,27 s) — Paketgröße ≠ Gesamtlimit.
- **Restore-Ramdisk ~121,64 MB** gesendet → danach **Pipe error** am **DeviceTree**-Schritt; Reconnect → SEP/Kernel ok, **kein 0x12AC** ([`t8006_ramdisk_handoff_001/report_summary_merged.json`](file:///Volumes/Install%20macOS%20Monterey/from_Desktop_2026-09-15/HomePod_Recovery_Research/artifacts/t8006_ramdisk_handoff_001/report_summary_merged.json)).
- **Vollrestore 18.08.** Exit 0, ASR/FS 100 % — **keine** Byte-Gesamtzahl → **keine** Grenzableitung.
- **`--ecid` String-vs-Int** — dokumentierte Software-Sackgasse (8-Min-Hänger).

## Bench 2026-11-26 (aktuell)

| PID | Bedeutung | Befund |
|-----|-----------|--------|
| **0x1281** | iBoot Recovery | Ramdisk-Upload **~121 MB OK** (attempt3) |
| **0x12AC** | RestoreOS | **SUCCESS** (~11 s nach bootx); `mobile.restored` **Protocol 15** |
| restored-Dialog | nach `StartRestore` + `RootTicket` | DataTypes u. a. `RootTicket`, später Stopp-Logik bei **NORData** (Mapper v2) |

**Schluss:** Fehlschläge Archiv = **Pipe/Handle + Moduswechsel**, nicht 2-GB-Ceiling. **Heutiger Pfad** erreicht **0x12AC** — anderes Host/Handoff (`attempt3` + irecovery-Tail).

## Protokoll-Pflicht (fortan)

Jeder USB-Sendeflow erfasst in JSON:

1. **USB-PID** vor/nach Schritt (`homepod_dfu_gate_check` / Watch-Poller).
2. **Komponente**, **Bytezahl**, **SHA256-Präfix**, **Start/Ende UTC**.
3. **Letzter erfolgreicher Schritt** + **Fehlercode** (z. B. `UsbError`, `ConnectionTerminated`).
4. **Getrennt:** 0x1281 (iBoot) vs. 0x12AC (RestoreOS) vs. `mobile.restored` (Port 62078).

Werkzeug: `experiments/luna_native_exec/usb_transfer_correlator.py` (Bench + optional SSD-Archiv).

## FIRST CODE

USB-Größenlimit ist **kein** Exec-Hebel; `mobile.restored`-DataRequests sind **separater** Pfad von CoreDevice.