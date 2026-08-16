# 01 — Discovery Timeline

Alle Zeiten lokal (CEST, Datei-mtime bzw. Log-Timestamp). Vertrauensstufen: **BESTÄTIGT** / **STARKER HINWEIS** / **OFFEN**.

| # | Datum | Uhrzeit | Ereignis | Datei | Befehl/API | Rückgabe | Interpretation | Stufe |
|---|-------|---------|----------|-------|------------|----------|----------------|-------|
| 1 | 2026-07-10 | ~13:52 | Help/Inventar `ddiServices` / preferredDDI | `logs/raw/20260710_135247_devicectl_help_device_info_ddiServices.*` | `devicectl help … ddiServices` | Help-Text | Host kennt DDI-Info-Subcommands | BESTÄTIGT |
| 2 | 2026-07-10 | 16:15–16:16 | SecureStart-Sweep inkl. Image-Mounter | `evidence/…/secure_start_service_sweep.stdout.txt` | `AMDeviceSecureStartService(com.apple.mobile.mobile_image_mounter)` | RC `0` / `0x00000000`, fd vorhanden, idle recv 0 Bytes | Dienst startbar über Mux; noch keine Query | BESTÄTIGT |
| 3 | 2026-07-10 | 18:07 | Erste Image-Mounter-Queries | `…/20260710_160844_image_mounter_query.stdout.txt` | `image_mounter_query_probe` | `DeveloperModeStatus=true`; `LookupImage_Developer` → `Status=Complete` + `ImageSignature` | Read-only Query-Pfad funktioniert | BESTÄTIGT |
| 4 | 2026-07-10 | 18:08 | Wiederholung Queries | `evidence/redacted/20260710_160844_image_mounter_query.stdout.txt` (+ extended/sweep) | dasselbe | identische Kernantworten | reproduzierbar | BESTÄTIGT |
| 5 | 2026-07-10 | 18:19 | Extended Probe (Nonce, Identifiers, Manifest, Cryptex) | `image_mounter_extended_probe_latest.stdout.txt` | mehrere Queries | Nonce/Identifiers OK; Manifest `InternalError`; CryptexNonce EOF | Lookup≠vollständige Personalization | BESTÄTIGT |
| 6 | 2026-07-10 | 18:27 | DDI Service Map Lauf | `ddi_map_*` | `run_ddi_service_map.sh` + probes | Image-Mounter Complete; `ddiServicesAvailable: false`; Text „Services are not enabled“; Tunnel acquired | Zwei Ebenen getrennt | BESTÄTIGT |
| 7 | 2026-07-10 | ~17:30–17:30 | Host-DDI-Hunt | `host_ddi_verdict.txt` | `host_ddi_asset_hunt.sh` | `TOOLS_OK_INPUT_MISSING` — kein AudioAccessory-DDI auf Host | Jackpot-Blocker hostseitig | BESTÄTIGT |
| 8 | 2026-07-10 | 21:30 | API-Map aus Open-Doors-Sweep | `mobile_image_mounter_api_map.md` + sweep log | API-Sweep 2 Pässe | Lookup-Typen Complete; Manifest InternalError | Kartierung ohne Mount | BESTÄTIGT |
| 9 | 2026-07-10 | ~19:00 | ReceiveBytes-Probe | receivebytes doc/log | ReceiveBytes-Fälle | Ack / teilweise InternalError; Gerät alive | Protokoll-Handshake, **kein** MountImage | BESTÄTIGT |
|10 | 2026-07-11 | 16:04–17:13 | CoreDevice Details (BootedOS) | `homepod_details.json`, tunnel details | `devicectl device info details` | Capabilities inkl. enableddiservices; `developerModeStatus: enabled`; `ddiServicesAvailable: false` | Zustand unverändert bzgl. DDI-Services | BESTÄTIGT |
|11 | 2026-07-11 | 14:46–14:52 | DDI Mount-Versuch durch Xcode/CoreDevice (Trace) | Desktop `homepod_trace_*` / DDI_ANALYSIS | Auto `enableddiservices` / tvOS_DDI transfer | Fehler `0xe800010f` MissingVariant boardID 34 chipID 32774 | Host-DDI passt nicht zu AudioAccessory | BESTÄTIGT |

### Bewusst nicht ausgeführt (laut Quell-Docs/Tool-Header)

- `MountImage` / `UnmountImage`
- `RollPersonalizationNonce` / Roll*
- IPSW-Restore als Teil der Image-Mounter-Spur
- Erfolgreiches `enableddiservices` mit passendem AudioAccessory-DDI (Input fehlt)

### Hinweis zu Uhrzeiten

Log-Ordnernamen nutzen UTC-ähnlich `20260710_160844`, Datei-mtime lokal ~18:08 CEST — beide konsistent zur Session am 10.07.2026.
