# Error Code Register

Only locally observed codes/returns. Meanings limited to what logs/docs state.

---

## `0xe800010f` / MissingVariant

- **Context:** Host attempts to personalize/mount `tvOS_DDI` for AudioAccessory
- **API or Tool:** CoreDevice / MobileDevice image mounter path (auto enable / transfer)
- **Preconditions:** BootedOS, CoreDevice trying DDI for boardID 34 / chipID 32774
- **Expected behavior:** (not assumed) successful personalization if variant exists
- **Observed behavior:** Error mounting image; missing requested variant for device
- **Interpretation:** Host DDI bundle lacks AudioAccessory5,1 / b520ap variant
- **What this does not prove:** That the device cannot run any DDI ever
- **Evidence:** `docs/01_DISCOVERY_TIMELINE.md` §11; `docs/10_FAILED_ATTEMPTS.md`; `evidence/redacted/host_ddi_verdict.txt`; `evidence/redacted/ddi_service_map.md`

---

## `0xe8000003`

- **Context:** `AMDeviceSecureStartService` on expected DDI RSD service names / some other services
- **API or Tool:** MobileDevice SecureStart
- **Preconditions:** BootedOS Mux session
- **Expected behavior:** Unknown if services existed
- **Observed behavior:** Start fails with `0xe8000003`; no fd
- **Interpretation:** Service not available via that SecureStart name/path (as logged)
- **What this does not prove:** Exact MobileDevice enum string beyond hex in these logs
- **Evidence:** `evidence/redacted/secure_start_service_sweep.stdout.txt` (e.g. restored); `evidence/redacted/ddi_service_map.md` (DDI daemons FAIL)

---

## `InternalError` (Manifest / ImageSignature)

- **Context:** `QueryPersonalizationManifest` ImageType=DeveloperDiskImage
- **API or Tool:** MIM XML query via `image_mounter_query_probe`
- **Preconditions:** Prior LookupImage Complete
- **Expected behavior:** Manifest or documented error
- **Observed behavior:** `Error=InternalError`; DetailedError MobileStorage Code=-3 “Invalid value for ImageSignature.”
- **Interpretation:** Lookup signature material insufficient/invalid for Manifest query
- **What this does not prove:** That LookupImage itself failed
- **Evidence:** `evidence/redacted/image_mounter_extended_probe_latest.stdout.txt`; `evidence/redacted/ddi_map_image_mounter_state.txt`

---

## ReceiveBytes Ack / InternalError

- **Context:** ReceiveBytes probe cases
- **API or Tool:** `image_mounter_receivebytes_probe`
- **Preconditions:** MIM SecureStart
- **Expected behavior:** Protocol acknowledgements
- **Observed behavior:** Many cases `ReceiveBytesAck`; send64 cases `InternalError`; `FINAL_device_alive yes`
- **Interpretation:** Service accepts some ReceiveBytes framing; not a completed image install
- **What this does not prove:** Successful personalized image upload/mount
- **Evidence:** `evidence/redacted/mobile_image_mounter_receivebytes_probe.md`

---

## Recovery Exit RC=0 without mode change

- **Context:** `AMRecoveryModeDeviceSetAutoBoot(true)` + `AMRecoveryModeDeviceReboot`
- **API or Tool:** `exit_recovery_once`
- **Preconditions:** USB Recovery PID 0x1281
- **Expected behavior:** (hoped) return to BootedOS — **not proven**
- **Observed behavior:** API returns success (rc=0) but device remains Recovery
- **Interpretation:** API success ≠ BootedOS transition for this device/path
- **What this does not prove:** That Reboot never runs; only that BootedOS was not achieved
- **Evidence:** `evidence/redacted/exit_recovery_failed_redacted.txt`

---

## SecureStart RC 0 (`mobile_image_mounter`)

- **Context:** Starting MIM service
- **API or Tool:** `AMDeviceSecureStartService`
- **Preconditions:** Lockdown session
- **Expected behavior:** Service connection
- **Observed behavior:** RC 0 / `0x00000000`, socket fd present
- **Interpretation:** Service reachable for subsequent queries
- **What this does not prove:** DDI mounted or developer services enabled
- **Evidence:** `evidence/redacted/secure_start_service_sweep.stdout.txt`; MIM probe headers

---

## `AMDeviceEnterRecovery` / `kAMDSuccess`

- **Context:** Controlled EnterRecovery test
- **API or Tool:** `enter_recovery_once` send-once
- **Preconditions:** BootedOS, paired
- **Expected behavior:** Recovery request accepted
- **Observed behavior:** `AMDeviceEnterRecovery 0x00000000 kAMDSuccess`; `ENTER_RECOVERY_SENT yes`
- **Interpretation:** Lockdown EnterRecovery succeeded once
- **What this does not prove:** DFU entry or automatic restore
- **Evidence:** `evidence/redacted/recovery_success_redacted.txt`
