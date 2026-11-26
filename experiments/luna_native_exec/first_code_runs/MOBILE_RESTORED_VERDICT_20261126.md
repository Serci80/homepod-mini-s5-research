# mobile.restored (Protokoll 15) — Verdict

**Artefakt-Root:** `restored_probe_20261126_150209/`

## Live (L)

| Schritt | Ergebnis |
|---------|----------|
| 0x1281 → `attempt3` → **0x12AC** | OK (wiederholt) |
| `RestoredClient` Port **62078** | `RestoreProtocolVersion` **15**, `SupportsImage4` |
| **QueryValue** (je eine USB-Session/Key) | **HardwareInfo**, **SavedDebugInfo**, **HardwareModel** mit Inhalt; `ApParameters` / `PreflightInfo` → **leeres Dict** (kein RSD-`getappparameters`-Äquivalent) |
| **StartRestore** + Peek (keine Data-Antworten) | 12 Nachrichten: Checkpoints `is_host_compatible` … `update_ticket`, dann **`DataRequestMsg: RootTicket`** → Stop |

## Exec / FIRST CODE

| Frage | Antwort |
|-------|---------|
| Eigenen Code über QueryValue? | **Nein** |
| `getappparameters`-Ersatz? | **Nein** über QueryKey; evtl. erst nach **DataRequest**-Dialog |
| Nächster technischer Hebel | **Selektive DataRequest-Antworten** (z. B. nur `RootTicket` aus letztem TSS) ohne `SystemImageData` / ASR |

## Werkzeuge

- `mobile_restored_readonly_probe.py` (v2, Reconnect pro Key)
- `restored_start_peek.py`
- `run_restored_12ac_pipeline.sh`

## Destruktiv

Vollständiges `StartRestore` mit Beantwortung aller `DataRequestMsg` = Finder-Restore — **R1/R2** Register; Peek-Lauf **ohne** Datenlieferung war kontrolliert.

## Update — RootTicket-Mapper (15:13)

**Artefakt:** `restored_probe_20261126_151335/restored_data_request_mapper.json`

- Session-Ticket aus **demselben** `attempt3`-Lauf → **`RootTicket` beantwortet**; Checkpoint `update_ticket` **ok**.
- Folge: `wait_for_storage`, `update_NAND_firmware` (noch **kein** `SystemImageData` im Log; Mapper-Timeout).
- **VDM `macvdmtool reboot`:** 12AC/Session zurück auf **1281** für wiederholbare Pipelines.
- **Wichtig:** Erste restored-Verbindung nach `bootx` nur für **Mapper** (kein QueryValue davor).

**FIRST CODE:** weiter **NEIN**.

## Tiefe Mapper + SSD-Einordnung (15:22)

**Artefakt:** `restored_probe_20261126_152026/`

- DataTypes: **`RootTicket`** (beantwortet), danach **`NORData`** (`FlashVersion1`) → bewusst `destructive_not_implemented`.
- USB-Korrelation: **~154 MB** iBoot-Upload-Komponenten, dann **0x12AC** — kein 2-GB-Abbruch ([`USB_TRANSFER_EPISTEMIK_20261126.md`](../../../docs/current/USB_TRANSFER_EPISTEMIK_20261126.md)).
- SSD-Archiv Aug 2026: Ramdisk OK, **Pipe** bei DeviceTree, **kein 12AC** — aktueller `attempt3`+irecovery-Tail **überwindet** dieses Modus-Problem; restored-Dialog ist **neuer** Hebel.