# Claim Matrix

Status values: **CONFIRMED** | **STRONG INDICATION** | **OPEN** | **REFUTED** | **NOT TESTED IN THIS REPOSITORY**

Evidence paths are relative to this repository. Prefer `evidence/redacted/`.

| Claim | Status | Evidence | Counter-evidence | Confidence | Notes |
|-------|--------|----------|------------------|------------|-------|
| USB BootedOS with PID 0x12B0 confirmed | CONFIRMED | `docs/02_CONNECTION_PATH.md`; `docs/08_CONFIRMED_FINDINGS.md`; USB PID references across DDI map docs in `evidence/redacted/ddi_service_map.md` | — | high | Separate from Recovery PID 0x1281 |
| Lockdown pairing confirmed | CONFIRMED | `evidence/redacted/homepod_details.json` (`pairingState`); `evidence/redacted/ddi_map_devicectl_info_details.txt`; MIM probes require session | — | high | MobileDevice Connect/StartSession path |
| CoreDevice wired tunnel confirmed | CONFIRMED | `evidence/redacted/ddi_map_devicectl_ddiServices.txt` (“Acquired tunnel connection”); `evidence/redacted/20260711_tunnel_details.txt`; `evidence/redacted/homepod_details.json` | — | high | CoreDevice path, parallel to Mux |
| `com.apple.mobile.mobile_image_mounter` reachable | CONFIRMED | `evidence/redacted/secure_start_service_sweep.stdout.txt`; `evidence/redacted/20260710_160844_image_mounter_query.stdout.txt` | — | high | Service name exact |
| SecureStart successful | CONFIRMED | `evidence/redacted/secure_start_service_sweep.stdout.txt` (RC 0); probe logs `AMDeviceSecureStartService 0` | — | high | Mux SecureStart |
| `QueryDeveloperModeStatus = true` | CONFIRMED | `evidence/redacted/20260710_160844_image_mounter_query.stdout.txt`; `evidence/redacted/image_mounter_extended_probe_latest.stdout.txt`; `evidence/redacted/ddi_map_image_mounter_state.txt`; `evidence/redacted/open_doors_image_mounter_sweep.stdout.txt` | — | high | Repeated |
| CoreDevice `developerModeStatus = enabled` | CONFIRMED | `evidence/redacted/ddi_map_devicectl_info_details.txt`; `evidence/redacted/homepod_details.json` | — | high | Independent of DDI services |
| `LookupImage` with `Status=Complete` | CONFIRMED | same MIM query/extended/sweep logs (`response_Status Complete`) | — | high | Lookup completion only |
| `ImageSignature` present | CONFIRMED | MIM logs list `response_key ImageSignature` | — | high | Key present; full blob often not dumped |
| Developer Image actually mounted | OPEN | — | `evidence/redacted/ddi_map_devicectl_ddiServices.txt` (services not enabled); `ddiServicesAvailable: false` | — | `Complete` ≠ mount proof |
| DDI Services active | REFUTED | — | `evidence/redacted/ddi_map_devicectl_ddiServices.txt`; `evidence/redacted/homepod_details.json` (`ddiServicesAvailable: false`); discovery SecureStart fails | high | Negatively confirmed |
| `ddiServicesAvailable = false` | CONFIRMED | `evidence/redacted/homepod_details.json`; `evidence/redacted/ddi_map_devicectl_info_details.txt` | — | high | |
| tvOS DDI compatible with AudioAccessory5,1 | REFUTED | — | MissingVariant `0xe800010f` in `docs/01_DISCOVERY_TIMELINE.md` / `docs/10_FAILED_ATTEMPTS.md`; `evidence/redacted/host_ddi_verdict.txt` | high | Host auto-mount failure |
| AudioAccessory-specific DDI variant missing | CONFIRMED | `evidence/redacted/host_ddi_verdict.txt` (`TOOLS_OK_INPUT_MISSING`, `audioOS_DDI_dir no`) | — | high | Host-side |
| ReceiveBytes leads to full upload | REFUTED | — | `evidence/redacted/mobile_image_mounter_receivebytes_probe.md` (Ack / InternalError; no MountImage success) | high | Protocol touch only |
| Manifest personalization possible | REFUTED | — | `evidence/redacted/image_mounter_extended_probe_latest.stdout.txt` (`InternalError` Invalid ImageSignature) | high | Nonce/Identifiers still work |
| Recovery Entry confirmed | CONFIRMED | `evidence/redacted/recovery_success_redacted.txt`; `docs/08_CONFIRMED_FINDINGS.md` (cross-track) | — | high | `AMDeviceEnterRecovery` / kAMDSuccess |
| Recovery Exit without Restore confirmed | REFUTED | — | `evidence/redacted/exit_recovery_failed_redacted.txt`; `docs/10_FAILED_ATTEMPTS.md` | high | API RC=0, stayed Recovery |
| USB Audio interface present | NOT TESTED IN THIS REPOSITORY | — | No SPAudio / USB-audio capture in this repository | n/a | USB audio enumeration was not captured in this repository and remains untested here. |
| Sleep/Wake path present | REFUTED | — | `docs/10_FAILED_ATTEMPTS.md`; capability listed but no notification name / successful post | high | Capability ≠ command |

### Empty / non-usable evidence files (DO NOT CITE)

| File | Bytes | Note |
|------|-------|------|
| `evidence/raw/20260710_160654_image_mounter_query.stdout.txt` | 0 | **EMPTY** — source log empty; do not cite as evidence |
| `evidence/raw/20260710_160810_image_mounter_query.stdout.txt` | 0 | **EMPTY** — source log empty; do not cite as evidence |
| matching `evidence/redacted/` copies | 0 | Same empty hash `e3b0c442…` — do not cite |

Cite instead: `evidence/redacted/20260710_160844_image_mounter_query.stdout.txt` (non-empty).
