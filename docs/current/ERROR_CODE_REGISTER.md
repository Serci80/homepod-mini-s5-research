# Error Code Register

Only locally observed codes/returns for this Recovery research track. Meanings limited to what logs/docs state.

---

## `kAMDSuccess` / `0x00000000` — `AMDeviceConnect`

- **Context:** Establish MobileDevice connection to BootedOS HomePod
- **Tool/API:** `enter_recovery_once` → `AMDeviceConnect`
- **Preconditions:** USB BootedOS, device paired / visible to MobileDevice
- **Expected:** Successful connect (as required for session)
- **Observed:** `0x00000000` / `kAMDSuccess`
- **Interpretation:** Connection accepted
- **What this does not prove:** Recovery mode entry or any durable USB mode change
- **Evidence:** `evidence/enter_recovery_preflight_redacted.txt`; `evidence/recovery_success_redacted.txt`

---

## `kAMDSuccess` / `0x00000000` — `AMDeviceStartSession`

- **Context:** Lockdown session after Connect
- **Tool/API:** `AMDeviceStartSession`
- **Preconditions:** Successful Connect
- **Expected:** Session usable for GetValue / EnterRecovery
- **Observed:** `0x00000000` / `kAMDSuccess`
- **Interpretation:** Lockdown session started
- **What this does not prove:** That EnterRecovery will succeed or that mode will change
- **Evidence:** same as Connect

---

## `kAMDSuccess` / `0x00000000` — `AMDeviceEnterRecovery`

- **Context:** Lockdown request `EnterRecovery` (phase 2 send-once)
- **Tool/API:** `AMDeviceEnterRecovery`
- **Preconditions:** BootedOS Connect + StartSession; ProductType check
- **Expected:** API accepts the request (host-side)
- **Observed:** `0x00000000` / `kAMDSuccess`; tool also prints `ENTER_RECOVERY_RC` / `ENTER_RECOVERY_NAME`
- **Interpretation:** **API accepted the request** (observation #1 in README)
- **What this does not prove:** Immediate or guaranteed transition to Recovery; USB/Finder confirmation is separate
- **Evidence:** `evidence/recovery_success_redacted.txt`; `docs/RECOVERY_CALL_GRAPH.md`

---

## `ENTER_RECOVERY_SENT=yes`

- **Context:** Tool instrumentation after calling `AMDeviceEnterRecovery`
- **Tool/API:** `enter_recovery_once` (`send-once` mode)
- **Preconditions:** EnterRecovery call path reached
- **Expected:** Flag set only when send path executes
- **Observed:** `ENTER_RECOVERY_SENT yes` on send-once; `no` on preflight
- **Interpretation:** **Command was sent** (observation #2) — exactly one request in the successful phase-2 run
- **What this does not prove:** Device is already in Recovery; does not replace USB/Finder confirmation
- **Evidence:** `evidence/recovery_success_redacted.txt`; `evidence/enter_recovery_preflight_redacted.txt`; `evidence/enter_recovery_orchestrator_redacted.log`

---

## RC=`0` / `0x00000000` — `AMRecoveryModeDeviceSetAutoBoot`

- **Context:** Software exit attempt while USB Recovery PID `0x1281`
- **Tool/API:** `exit_recovery_once` → `AMRecoveryModeDeviceSetAutoBoot(true)`
- **Preconditions:** Recovery mode device handle
- **Expected:** (hoped) prepare auto-boot toward BootedOS — **not proven as state outcome**
- **Observed:** `rc=0x00000000` / ok
- **Interpretation:** API reported success
- **What this does not prove:** Transition to BootedOS
- **Evidence:** `evidence/exit_recovery_failed_redacted.txt`; `docs/RECOVERY_EXIT_RESULTS.md`

---

## RC=`0` / `0x00000000` — `AMRecoveryModeDeviceReboot`

- **Context:** Same exit attempt, after SetAutoBoot
- **Tool/API:** `AMRecoveryModeDeviceReboot`
- **Preconditions:** Recovery mode; SetAutoBoot called
- **Expected:** (hoped) reboot into BootedOS — **not proven**
- **Observed:** `rc=0x00000000` / ok
- **Interpretation:** API reported success
- **What this does not prove:** BootedOS reached
- **Evidence:** `evidence/exit_recovery_failed_redacted.txt`

---

## RC=`0` without state change (BootedOS)

- **Context:** Combined SetAutoBoot + Reboot exit path
- **Tool/API:** `exit_recovery_once`
- **Preconditions:** Recovery `0x1281`
- **Expected:** If RC=0 meant mode exit, USB would show BootedOS `0x12B0`
- **Observed:** Both APIs RC=0; **visible state remained Recovery**
- **Interpretation:** **API success ≠ BootedOS transition** for this device/path
- **What this does not prove:** That reboot never occurred internally; only that BootedOS was not achieved as observed
- **Evidence:** `evidence/exit_recovery_failed_redacted.txt`; `docs/NEGATIVE_RESULTS.md`

---

## irecovery return class (no BootedOS)

- **Context:** Alternate software exit attempts
- **Tool/API:** `irecovery` variants (`setenv` / `saveenv` / `reboot` / `go` / `-n`)
- **Preconditions:** Recovery USB
- **Expected:** (hoped) BootedOS
- **Observed:** Remained Recovery; **exact numeric return codes per variant not archived** as separate evidence files in this repository
- **Interpretation:** Same failure class as MobileDevice exit: no confirmed return to BootedOS
- **What this does not prove:** Detailed irecovery protocol semantics beyond the documented outcome
- **Evidence:** `evidence/exit_recovery_failed_redacted.txt`; `docs/RECOVERY_EXIT_RESULTS.md`

---

## `ENTER_RECOVERY_SENT=skipped_already_in_recovery`

- **Context:** Adjacent DFU / PutIntoDFU tooling can skip calling EnterRecovery when the operator asserts the device is already in Recovery (`--already-in-recovery`)
- **Tool/API:** Related PutIntoDFU phase tooling (not `enter_recovery_once`)
- **Preconditions:** Operator flag / already-recovery assumption
- **Expected:** EnterRecovery not sent; DFU path may continue separately
- **Observed:** **Not present** in this repository’s EnterRecovery evidence (`recovery_success_redacted.txt` shows `yes`, not `skipped_…`)
- **Interpretation:** Token means “EnterRecovery intentionally skipped”; it is **not** an AMD error code and **not** observed on the EnterRecovery success log archived here
- **What this does not prove:** Anything about `AMDeviceEnterRecovery` success or Recovery→BootedOS exit
- **Evidence:** none in this repository’s recovery evidence set (documented for completeness / non-confusion only)

---

## Orchestrator `EnterRecovery abgeschlossen rc=0`

- **Context:** Shell wrapper around send-once
- **Tool/API:** `homepod_enter_recovery_runtime_test.sh`
- **Preconditions:** Phase 2 send
- **Expected:** Tool process exit 0 on API success path
- **Observed:** `EnterRecovery abgeschlossen rc=0`
- **Interpretation:** Host process completed without tool-level failure after send
- **What this does not prove:** USB/Finder recovery confirmation by itself
- **Evidence:** `evidence/enter_recovery_orchestrator_redacted.log`
