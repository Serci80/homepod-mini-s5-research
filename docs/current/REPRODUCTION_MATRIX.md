# Reproduction Matrix

Paths are relative. No absolute host paths.

Columns: **Test** | **Preconditions** | **Tool/API** | **Command** | **Expected** | **Observed** | **Result** | **Evidence**

Legend for **Result:** PASS / FAIL / PARTIAL / DOCUMENTED / NOT EXECUTED IN THIS EXPORT

---

## A) USB BootedOS Discovery

| Test | Preconditions | Tool/API | Command | Expected | Observed | Result | Evidence | Kind |
|------|---------------|----------|---------|----------|----------|--------|----------|------|
| A1 USB PID BootedOS | Device powered, USB-C attached | `ioreg` / docs | USB inspect | PID `0x12B0` | BootedOS `0x12B0` documented | PASS | `docs/USB_BOOTEDOS.md`; `docs/PROJECT_STATUS.md` | read-only · executed historically · PID observed |

---

## B) MobileDevice Connection

| Test | Preconditions | Tool/API | Command | Expected | Observed | Result | Evidence | Kind |
|------|---------------|----------|---------|----------|----------|--------|----------|------|
| B1 AMDeviceConnect | BootedOS, paired | `enter_recovery_once` / `AMDeviceConnect` | `preflight` or `send-once` | `kAMDSuccess` | `0x00000000` / `kAMDSuccess` | PASS | `evidence/enter_recovery_preflight_redacted.txt`; `evidence/recovery_success_redacted.txt` | read-only (connect) · executed · RC=`0x00000000` |

---

## C) Session Start

| Test | Preconditions | Tool/API | Command | Expected | Observed | Result | Evidence | Kind |
|------|---------------|----------|---------|----------|----------|--------|----------|------|
| C1 AMDeviceStartSession | After successful Connect | `AMDeviceStartSession` | same modes | `kAMDSuccess` | `0x00000000` / `kAMDSuccess` | PASS | same as B1 | session · executed · RC=`0x00000000` |

---

## D) Recovery Preflight

| Test | Preconditions | Tool/API | Command | Expected | Observed | Result | Evidence | Kind |
|------|---------------|----------|---------|----------|----------|--------|----------|------|
| D1 Lockdown GetValue only | BootedOS session | `enter_recovery_once preflight` | orchestrator Phase 1 | Connect/Session OK; **no** EnterRecovery | ProductType `AudioAccessory5,1`; `ENTER_RECOVERY_SENT no` | PASS | `evidence/enter_recovery_preflight_redacted.txt`; `evidence/enter_recovery_orchestrator_redacted.log` | **read-only** · executed · no state-changing recovery send |

---

## E) Recovery Send

| Test | Preconditions | Tool/API | Command | Expected | Observed | Result | Evidence | Kind |
|------|---------------|----------|---------|----------|----------|--------|----------|------|
| E1 AMDeviceEnterRecovery once | Preflight OK; BootedOS | `enter_recovery_once send-once` via runtime script | Phase 2 `--send-only` | API accept + send flag | `AMDeviceEnterRecovery 0x00000000 kAMDSuccess`; `ENTER_RECOVERY_SENT yes`; orchestrator `rc=0` | PASS (API+send) | `evidence/recovery_success_redacted.txt`; `evidence/enter_recovery_orchestrator_redacted.log` | **state-changing** · executed exactly once · RC=`0x00000000` |

**Limit:** E1 proves API acceptance and send logging — **not** by itself the durable USB/Finder state.

---

## F) Finder/USB Recovery Confirmation

| Test | Preconditions | Tool/API | Command | Expected | Observed | Result | Evidence | Kind |
|------|---------------|----------|---------|----------|----------|--------|----------|------|
| F1 USB PID after send | After E1 | USB poll / docs | observe | Recovery PID | `0x1281` documented | PASS | `docs/RECOVERY_CONFIRMED.md`; `docs/USB_BOOTEDOS.md` | observation · executed historically |
| F2 Finder recovery UI | After E1 | Finder | visual | Recovery mode UI | Finder showed recovery | PASS | `docs/RECOVERY_CONFIRMED.md`; local screenshot (gitignored) | observation · executed historically |

---

## G) Recovery Exit via MobileDevice APIs

| Test | Preconditions | Tool/API | Command | Expected | Observed | Result | Evidence | Kind |
|------|---------------|----------|---------|----------|----------|--------|----------|------|
| G1 SetAutoBoot + Reboot | USB Recovery `0x1281` | `exit_recovery_once` / `AMRecoveryModeDeviceSetAutoBoot(true)` + `AMRecoveryModeDeviceReboot` | run tool | (hoped) BootedOS | Both RC=`0x00000000`; **stayed Recovery** | FAIL (state) / PASS (API RC logged) | `evidence/exit_recovery_failed_redacted.txt`; `docs/RECOVERY_EXIT_RESULTS.md` | **state-changing attempt** · executed · RC=0 without BootedOS |

---

## H) Recovery Exit via irecovery

| Test | Preconditions | Tool/API | Command | Expected | Observed | Result | Evidence | Kind |
|------|---------------|----------|---------|----------|----------|--------|----------|------|
| H1 irecovery variants | Recovery `0x1281` | `irecovery` | setenv / saveenv / reboot / go / `-n` | (hoped) BootedOS | Stayed Recovery | FAIL | `evidence/exit_recovery_failed_redacted.txt`; `docs/RECOVERY_EXIT_RESULTS.md` | **state-changing attempt** · executed · no BootedOS |

Exact per-command irecovery numeric codes are **not** archived as separate files in this repository; outcome class is documented.

---

## I) Return via Finder Update/Restore

| Test | Preconditions | Tool/API | Command | Expected | Observed | Result | Evidence | Kind |
|------|---------------|----------|---------|----------|----------|--------|----------|------|
| I1 Finder Aktualisieren/Wiederherstellen | Device in Recovery | Finder UI | Update/Restore | Return to BootedOS | RestoreOS `0x12AC` then BootedOS `0x12B0` | PASS | `docs/RECOVERY_EXIT_RESULTS.md`; `docs/PROJECT_STATUS.md` | **firmware path** · executed historically · only proven return |

**Limit:** Not a lightweight software exit; not wired into the Control Panel.

---

## J) Control Panel Status

| Test | Preconditions | Tool/API | Command | Expected | Observed | Result | Evidence | Kind |
|------|---------------|----------|---------|----------|----------|--------|----------|------|
| J1 Status menu | Local config present | `tools/homepod_control_panel.sh` option `[1]` | Status | USB PID + mode labels; optional `devicectl` | Read-only status path implemented | DOCUMENTED | `tools/homepod_control_panel.sh`; `docs/CONTROL_PANEL.md` | **read-only** · prepared/implemented · no auto recovery |

---

## K) Control Panel Recovery Guardrails

| Test | Preconditions | Tool/API | Command | Expected | Observed | Result | Evidence | Kind |
|------|---------------|----------|---------|----------|----------|--------|----------|------|
| K1 No auto EnterRecovery on start | Panel launch | panel | start | No send | Comment + menu only; no auto call | PASS (by design) | `tools/homepod_control_panel.sh` header; `docs/CONTROL_PANEL.md` | read-only start |
| K2 Double confirm | User chooses `[2]` | panel | require 2× `RECOVERY` | Abort unless exact | Implemented | DOCUMENTED | same | guardrail |
| K3 Exit disabled | User chooses `[3]` | panel | refuse even on `BOOT` | No exit tool run | Explicit refuse | DOCUMENTED | same | no software exit claimed |
| K4 Sleep/Wake disabled | `[4]`/`[5]` | panel | message only | No notification post | Implemented | DOCUMENTED | same | no Sleep/Wake |

---

### Cross-cutting limits

- CoreDevice tunnel docs exist for BootedOS identity; **EnterRecovery uses MobileDevice/Lockdown**, not CoreDevice service start.
- No new device tests were performed for this audit export.
