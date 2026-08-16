# Reproduction Matrix

Legend: **RO** = read-only · **SC** = state-changing · **EXEC** = executed · **PREP** = prepared only

| ID | Test | Preconditions | Tool/API | Command or Request | Expected | Observed | Result | Evidence |
|----|------|---------------|----------|--------------------|----------|----------|--------|----------|
| A1 | USB / BootedOS Discovery | Device USB-C attached | ioreg / system_profiler / docs | USB inventory | PID 0x12B0 HomePod | BootedOS PID 0x12B0 documented | PASS | `docs/02_CONNECTION_PATH.md`, `docs/08_CONFIRMED_FINDINGS.md` |
| B1 | Lockdown / Pairing | BootedOS | MobileDevice / CoreDevice details | Pairing state read | paired | `pairingState: paired` | PASS RO EXEC | `evidence/redacted/homepod_details.json` |
| C1 | CoreDevice Tunnel | Paired | `devicectl` / CoreDevice | device info / ddiServices | tunnel usable | “Acquired tunnel connection” | PASS RO EXEC | `evidence/redacted/ddi_map_devicectl_ddiServices.txt` |
| D1 | MIM SecureStart | Paired BootedOS | `AMDeviceSecureStartService` | `com.apple.mobile.mobile_image_mounter` | RC 0 | RC 0, fd present | PASS RO EXEC | `evidence/redacted/secure_start_service_sweep.stdout.txt` |
| E1 | QueryDeveloperModeStatus | MIM started | `image_mounter_query_probe` | Command=QueryDeveloperModeStatus | boolean status | `DeveloperModeStatus=true` | PASS RO EXEC | `evidence/redacted/20260710_160844_image_mounter_query.stdout.txt` |
| F1 | LookupImage Developer | MIM started | same | LookupImage ImageType=Developer | Status field | `Status=Complete` + ImageSignature key | PASS RO EXEC | same + extended/sweep |
| F2 | LookupImage Personalized/DDI/Cryptex | MIM started | same / API sweep | LookupImage variants | Status | Complete for listed types | PASS RO EXEC | `evidence/redacted/open_doors_image_mounter_sweep.stdout.txt` |
| G1 | Personalization Nonce | MIM started | QueryNonce | ImageType=DeveloperDiskImage / Cryptex | nonce data | length 48 | PASS RO EXEC | `evidence/redacted/image_mounter_extended_probe_latest.stdout.txt` |
| G2 | Personalization Identifiers | MIM started | QueryPersonalizationIdentifiers | DeveloperDiskImage | identifier keys | 8 keys returned | PASS RO EXEC | same |
| H1 | Manifest Request | MIM started | QueryPersonalizationManifest | DeveloperDiskImage | manifest or clear error | `InternalError` Invalid ImageSignature | FAIL RO EXEC | same |
| I1 | ReceiveBytes cases | MIM started | `image_mounter_receivebytes_probe` | ReceiveBytes variants | protocol response | Ack / some InternalError; device alive | PARTIAL RO/handshake EXEC | `evidence/redacted/mobile_image_mounter_receivebytes_probe.md` |
| J1 | DDI service status | Tunnel | `devicectl device info ddiServices --no-auto-mount-ddis` | status | enabled? | “not enabled” | NEGATIVE RO EXEC | `evidence/redacted/ddi_map_devicectl_ddiServices.txt` |
| J2 | Expected DDI RSD SecureStart | BootedOS | `ddi_service_discovery` | SecureStart daemon names | RC 0 | `0xe8000003` | FAIL RO EXEC | `evidence/redacted/ddi_service_discovery.stdout.txt`, `evidence/redacted/ddi_service_map.md` |
| J3 | Host DDI hunt | Host only | `host_ddi_asset_hunt.sh` | scan DeveloperDiskImages | AudioAccessory DDI | `TOOLS_OK_INPUT_MISSING` | FAIL host EXEC | `evidence/redacted/host_ddi_verdict.txt` |
| K1 | Recovery Entry | BootedOS + approval | `enter_recovery_once` send-once | `AMDeviceEnterRecovery` | kAMDSuccess | kAMDSuccess, ENTER_RECOVERY_SENT yes | PASS SC EXEC | `evidence/redacted/recovery_success_redacted.txt` |
| L1 | Recovery Exit SetAutoBoot+Reboot | Device in Recovery | `exit_recovery_once` | SetAutoBoot(true)+Reboot | BootedOS | RC=0, stayed Recovery | FAIL SC EXEC | `evidence/redacted/exit_recovery_failed_redacted.txt` |
| L2 | irecovery exit variants | Recovery | irecovery | setenv/saveenv/reboot/go/-n | BootedOS | stayed Recovery | FAIL SC EXEC | `evidence/redacted/exit_recovery_failed_redacted.txt` |

### Constraints

- MIM query probes: **RO**, explicitly no MountImage / Upload / Restore.
- Open-doors sweep: **RO**, `no_mount_no_roll`.
- ReceiveBytes: protocol handshake; **not** proven full image install.
- Recovery Entry/Exit: state-changing; documented from archived runs — **not re-executed** in this audit pass.
