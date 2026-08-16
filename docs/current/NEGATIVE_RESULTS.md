# Negative Results

Each item: Goal · Attempt · Observed · Meaning · Invalid conclusion · Evidence

---

## 1. `kAMDSuccess` allein ist kein Zustandsbeweis

- **Goal:** Treat API success as proof the device is in Recovery
- **Attempt:** Read `AMDeviceEnterRecovery` → `kAMDSuccess` in isolation
- **Observed:** API success co-occurs with later USB/Finder recovery, but exit path also shows RC=0 without BootedOS
- **Meaning:** Success codes report host/API acceptance, not durable device mode
- **Invalid conclusion:** “`kAMDSuccess` guarantees mode change”
- **Evidence:** `evidence/recovery_success_redacted.txt`; `evidence/exit_recovery_failed_redacted.txt`; README Research Summary

---

## 2. Recovery-Exit-API meldet Erfolg, Gerät bleibt Recovery

- **Goal:** Leave Recovery via MobileDevice recovery-mode APIs
- **Attempt:** `AMRecoveryModeDeviceSetAutoBoot(true)` + `AMRecoveryModeDeviceReboot`
- **Observed:** Both return success; device remains Recovery
- **Meaning:** Exit APIs can succeed without BootedOS
- **Invalid conclusion:** “Exit works because RC=0”
- **Evidence:** `evidence/exit_recovery_failed_redacted.txt`; `docs/RECOVERY_EXIT_RESULTS.md`

---

## 3. SetAutoBoot + Reboot führt nicht zu BootedOS

- **Goal:** Return to BootedOS without Finder
- **Attempt:** Same exit tool path
- **Observed:** No BootedOS PID `0x12B0` after success RCs
- **Meaning:** This software path is not a confirmed exit
- **Invalid conclusion:** “Reboot API is broken everywhere” (only: BootedOS not achieved here)
- **Evidence:** `evidence/exit_recovery_failed_redacted.txt`

---

## 4. irecovery setenv/saveenv/reboot/go/`-n` führt nicht zu BootedOS

- **Goal:** Alternate software exit
- **Attempt:** Documented irecovery variants
- **Observed:** Remained Recovery
- **Meaning:** Same outcome class as MobileDevice exit
- **Invalid conclusion:** “irecovery never communicates” (outcome is no BootedOS return)
- **Evidence:** `evidence/exit_recovery_failed_redacted.txt`; `docs/RECOVERY_EXIT_RESULTS.md`

---

## 5. Kein belegter Software-Exit ohne Finder

- **Goal:** Soft return to BootedOS
- **Attempt:** MobileDevice exit + irecovery; power cycle noted as unreliable without Mac
- **Observed:** Only Finder Update/Restore confirmed as return path
- **Meaning:** Software-only exit remains unproven
- **Invalid conclusion:** “No return path exists at all” (Finder path exists)
- **Evidence:** `docs/RECOVERY_EXIT_RESULTS.md`; `docs/PROJECT_STATUS.md`

---

## 6. Kein Sleep-Befehl

- **Goal:** Put HomePod to sleep via research tools/panel
- **Attempt:** Panel Sleep entry; prior research for notification names
- **Observed:** Sleep disabled; no proven command
- **Meaning:** Sleep control not established
- **Invalid conclusion:** “Capability listing implies Sleep works”
- **Evidence:** `docs/CONTROL_PANEL.md`; `docs/OPEN_QUESTIONS.md`; README

---

## 7. Kein Wake-Befehl

- **Goal:** Wake HomePod via research tools/panel
- **Attempt:** Panel Wake entry; no confirmed API path in this track
- **Observed:** Wake disabled; not proven
- **Meaning:** Wake control not established
- **Invalid conclusion:** Symbol presence equals working Wake
- **Evidence:** `docs/CONTROL_PANEL.md`; README

---

## 8. Kein bestätigter Darwin-Notification-Name

- **Goal:** Use Darwin notification post for Sleep/Wake
- **Attempt:** Capability / help surfaces without a confirmed sleep/wake name in this research track
- **Observed:** No confirmed notification name for Sleep/Wake
- **Meaning:** Cannot claim a notification-based Sleep/Wake path
- **Invalid conclusion:** Invent a notification name
- **Evidence:** `docs/OPEN_QUESTIONS.md`; `docs/CONTROL_PANEL.md`

---

## 9. Kein USB-Audio-Nachweis in diesem Repo

- **Goal:** Claim USB audio interface enumeration
- **Attempt:** Search this repository for SPAudio / USB-audio captures
- **Observed:** No archived positive USB-audio evidence here
- **Meaning:** Claim status = NOT TESTED IN THIS REPOSITORY
- **Invalid conclusion:** Global “HomePod has/hasn’t USB audio” from this repo alone
- **Evidence:** `docs/CLAIM_MATRIX.md` (USB-Audio row); no audio capture file in `evidence/`

---

## 10. Kein automatischer Recovery-Exit im Panel

- **Goal:** One-click leave recovery
- **Attempt:** Panel option `[3]`
- **Observed:** Explicitly disabled; even typing `BOOT` refuses action
- **Meaning:** Panel will not claim an unproven exit
- **Invalid conclusion:** “Panel can soft-exit Recovery”
- **Evidence:** `tools/homepod_control_panel.sh`; `docs/CONTROL_PANEL.md`

---

## 11. Kein Restore/Update im Panel

- **Goal:** Automate Finder Restore/Update from panel
- **Attempt:** Review panel features
- **Observed:** No Restore/Update action wired
- **Meaning:** Firmware return path stays manual (Finder)
- **Invalid conclusion:** “Panel performs Update/Restore”
- **Evidence:** `docs/CONTROL_PANEL.md`; `tools/homepod_control_panel.sh`
