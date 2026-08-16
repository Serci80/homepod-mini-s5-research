# 03 — mobile_image_mounter

## Entdeckung

1. Service-Name aus MobileDevice-Strings / SecureStart-Sweep: `com.apple.mobile.mobile_image_mounter`
2. SecureStart RC 0 (2026-07-10 16:16) — Socket, idle ohne Query
3. Eigenes Tool `image_mounter_query_probe.c` (OSS-Referenz: libimobiledevice `mobile_image_mounter.c`) sendet read-only Commands

## Service

| Feld | Wert | Stufe |
|------|------|-------|
| Exakter Name | `com.apple.mobile.mobile_image_mounter` | BESTÄTIGT |
| Start | `AMDeviceSecureStartService` | BESTÄTIGT |
| Start-RC | `0` / `0x00000000` | BESTÄTIGT |
| Protokoll | Length-prefixed XML plist (`recv_body_magic xml`) | BESTÄTIGT |
| Mode-Flags in Logs | `read_only_queries_no_mount` / `…_no_roll` | BESTÄTIGT |

## QueryDeveloperModeStatus vs LookupImage

| | QueryDeveloperModeStatus | LookupImage |
|--|--------------------------|-------------|
| Zweck | Developer-Mode-Flag abfragen | Image-Typ nachschlagen |
| Typische Antwort-Keys | `DeveloperModeStatus` | `Status`, `ImageSignature` |
| Beobachteter Wert | `true` | `Complete` |
| Beweis für Mount? | nein | **nein** — nur Lookup-Completion |

## ImageType-Werte mit Status=Complete (belegt)

- Developer
- Personalized
- DeveloperDiskImage
- Cryptex

## Weitere Queries

| Query | Ergebnis | Stufe |
|-------|----------|-------|
| QueryNonce (DeveloperDiskImage / Cryptex) | `PersonalizationNonce` length 48 | BESTÄTIGT |
| QueryPersonalizationIdentifiers | 8 Keys (ChipID, BoardId, UniqueChipID, …) | BESTÄTIGT |
| QueryPersonalizationManifest (DeveloperDiskImage) | `InternalError` — Invalid ImageSignature | BESTÄTIGT |
| QueryCryptexNonce | EOF on header | BESTÄTIGT |

## A–E Klassifikation

| Punkt | Status | Begründung |
|-------|--------|------------|
| A Developer Mode enabled | **bestätigt** | `DeveloperModeStatus=true` + CoreDevice `developerModeStatus: enabled` |
| B Developer Image bekannt | **bestätigt** (Lookup) | `LookupImage_*` → Complete + ImageSignature-Key |
| C Image personalisiert | **starker Hinweis** | Personalized Lookup Complete + Nonce/Identifiers; Manifest scheitert |
| D Image gemountet | **nicht belegt** | Kein MountImage-Log; Complete≠Mount; DDI-Services aus |
| E Developer Services verfügbar | **nicht belegt / negativ** | `ddiServicesAvailable: false` |

## ReceiveBytes (historisch)

Separater Probe: ReceiveBytesAck in mehreren Cases; bei Send64 teils InternalError; `FINAL_device_alive yes`.  
**Interpretation:** Protokoll spricht an — **kein** Beleg für erfolgreichen Image-Upload/Mount.

## Befehlstabelle (Kernläufe)

| Schritt | Befehl/API | Argumente | Rückgabe | Wirkung | Beleg |
|---------|------------|-----------|----------|---------|-------|
| SecureStart Sweep | `AMDeviceSecureStartService` | `com.apple.mobile.mobile_image_mounter` | RC 0, fd yes, recv_bytes_2s 0 | Connect only | `evidence/…/secure_start_service_sweep.stdout.txt` |
| Probe Start | `image_mounter_query_probe` | read_only_queries_no_mount | PROBE_START… | Session+Service | `…/160844_image_mounter_query.stdout.txt` |
| Query DM | Command QueryDeveloperModeStatus | — | DeveloperModeStatus=true | Query | dieselben |
| Lookup Dev | LookupImage ImageType=Developer | — | Status=Complete; ImageSignature | Query | dieselben |
| Lookup Pers | ImageType=Personalized | — | Complete + Signature | Query | extended / ddi_map state |
| Lookup DDI | ImageType=DeveloperDiskImage | — | Complete + Signature | Query | extended |
| Lookup Cryptex | ImageType=Cryptex | — | Complete + Signature | Query | open_doors sweep |
| QueryNonce | ImageType=DeveloperDiskImage | — | PersonalizationNonce len 48 | Query | extended |
| QueryIdentifiers | ImageType=DeveloperDiskImage | — | 8 keys | Query | extended |
| QueryManifest | ImageType=DeveloperDiskImage | — | InternalError Invalid ImageSignature | Query fail | extended |
| QueryCryptexNonce | — | — | EOF_on_header | Query fail | extended |
| ddiServices | `devicectl device info ddiServices --no-auto-mount-ddis` | device | not enabled | read-only info | `ddi_map_devicectl_ddiServices.txt` |
| Details | `devicectl device info details` | device | flags+capabilities | read-only | details TXT/JSON |
| Host hunt | `host_ddi_asset_hunt.sh` | — | TOOLS_OK_INPUT_MISSING | host only | `host_ddi_verdict.txt` |

Alle Tabellenzeilen: **keine** Mount-/Restore-Zustandsänderung belegt.
