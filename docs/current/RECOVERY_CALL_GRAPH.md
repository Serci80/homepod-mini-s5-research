# Recovery Call Graph

Enter Recovery uses **MobileDevice / Lockdown** only.  
Do **not** mix this path with CoreDevice tunnel / `devicectl` service start (CoreDevice is parallel identity/status, not the EnterRecovery send path).

```
homepod_enter_recovery_runtime_test.sh
  → builds / invokes enter_recovery_once
    → links MobileDevice.framework
      → AMDeviceConnect
      → AMDeviceStartSession
      → (preflight: GetValue only | send-once: AMDeviceEnterRecovery)
      → return-code handling / ENTER_RECOVERY_SENT
  → writes phase2 / probe logs
  → later USB/Finder confirmation (separate observation)
```

---

## Stage 0 — Orchestrator

| Field | Value |
|-------|-------|
| **File** | `source/homepod_enter_recovery_runtime_test.sh` |
| **Function** | Shell orchestration (build, optional USB/log trace, Phase 1 preflight, Phase 2 send-only) |
| **Arguments** | e.g. Phase 2 `--send-only` on existing trace (as logged) |
| **Return** | Host process `rc=0` after send path (`EnterRecovery abgeschlossen rc=0`) |
| **Output** | Orchestrator log (redacted copy: `evidence/enter_recovery_orchestrator_redacted.log`); original runtime dir also contained `phase2_enter_recovery.txt` (content mirrored in success evidence) |
| **Evidence** | `evidence/enter_recovery_orchestrator_redacted.log` |

**Planes:** Shell host only. Does not call CoreDevice for EnterRecovery.

---

## Stage 1 — Tool binary

| Field | Value |
|-------|-------|
| **File** | `source/enter_recovery_once.c` → binary `tools/enter_recovery_once` (gitignored build artifact) |
| **Function** | `main` / modes `preflight` \| `send-once` |
| **Arguments** | Mode + optional UDID |
| **Return** | Process RC mirrors last AMD status (`PROBE_END rc=…`) |
| **Output** | Tab-separated probe lines to stdout (captured as evidence) |
| **Evidence** | `evidence/enter_recovery_preflight_redacted.txt`; `evidence/recovery_success_redacted.txt` |

Forbidden by design in this tool: PutIntoDFU, StartService, SetValue, Restore, Pair/Unpair.

---

## Stage 2 — MobileDevice.framework

| Field | Value |
|-------|-------|
| **File** | System `MobileDevice.framework` (not vendored in this repo) |
| **Function** | Host framework providing AMD APIs |
| **Arguments** | Linked at compile time by the tool |
| **Return** | n/a (library) |
| **Output** | n/a |
| **Evidence** | Tool source weak-imports; no Apple binary shipped here |

---

## Stage 3 — `AMDeviceConnect`

| Field | Value |
|-------|-------|
| **File** | `source/enter_recovery_once.c` |
| **Function** | `AMDeviceConnect(AMDeviceRef)` |
| **Arguments** | Matched device ref (USB interface type 1 in logs) |
| **Return** | `0x00000000` / `kAMDSuccess` |
| **Output** | `AMDeviceConnect\t0x00000000\tkAMDSuccess` |
| **Evidence** | preflight + success redacted logs |

---

## Stage 4 — `AMDeviceStartSession`

| Field | Value |
|-------|-------|
| **File** | `source/enter_recovery_once.c` |
| **Function** | `AMDeviceStartSession(AMDeviceRef)` |
| **Arguments** | Same device ref |
| **Return** | `0x00000000` / `kAMDSuccess` |
| **Output** | `AMDeviceStartSession\t0x00000000\tkAMDSuccess` |
| **Evidence** | preflight + success redacted logs |

---

## Stage 5a — Preflight only (no EnterRecovery)

| Field | Value |
|-------|-------|
| **File** | `source/enter_recovery_once.c` (`MODE preflight`) |
| **Function** | `AMDeviceCopyValue` / ProductType check |
| **Arguments** | Lockdown keys (ProductType, BuildVersion, …) |
| **Return** | Session ends with `ENTER_RECOVERY_SENT no` |
| **Output** | `evidence/enter_recovery_preflight_redacted.txt` |
| **Evidence** | same; orchestrator Phase 1 |

---

## Stage 5b — `AMDeviceEnterRecovery`

| Field | Value |
|-------|-------|
| **File** | `source/enter_recovery_once.c` (`MODE send-once`) |
| **Function** | `AMDeviceEnterRecovery(AMDeviceRef)` — Lockdown request `EnterRecovery` |
| **Arguments** | Device with active session |
| **Return** | `0x00000000` / `kAMDSuccess` |
| **Output** | `SENDING AMDeviceEnterRecovery`; `AMDeviceEnterRecovery 0x00000000 kAMDSuccess`; `ENTER_RECOVERY_SENT yes` |
| **Evidence** | `evidence/recovery_success_redacted.txt` |

This is **API acceptance** + **send instrumentation** only.

---

## Stage 6 — Return-code handling

| Field | Value |
|-------|-------|
| **File** | `source/enter_recovery_once.c` |
| **Function** | Print `ENTER_RECOVERY_RC`, `ENTER_RECOVERY_NAME`; `AMDeviceStopSession` / `AMDeviceDisconnect`; `PROBE_END` |
| **Arguments** | RC from EnterRecovery |
| **Return** | Tool exits with AMD status on success path `0x00000000` |
| **Output** | Captured as phase2 / success evidence |
| **Evidence** | `evidence/recovery_success_redacted.txt`; orchestrator `rc=0` |

---

## Stage 7 — Log artifact (`phase2_enter_recovery.txt`)

| Field | Value |
|-------|-------|
| **File** | Runtime export historically named `phase2_enter_recovery.txt` (content represented publicly by `evidence/recovery_success_redacted.txt`) |
| **Function** | Persist stdout of send-once |
| **Arguments** | n/a |
| **Return** | n/a |
| **Output** | Redacted public copy above |
| **Evidence** | `evidence/recovery_success_redacted.txt` |

---

## Stage 8 — USB / Finder confirmation (separate plane)

| Field | Value |
|-------|-------|
| **File** | Observation docs (not MobileDevice return) |
| **Function** | USB PID poll + Finder UI |
| **Arguments** | n/a |
| **Return** | Observed Recovery PID `0x1281`; Finder recovery UI |
| **Output** | Documented in `docs/RECOVERY_CONFIRMED.md`; optional local screenshot (gitignored) |
| **Evidence** | `docs/RECOVERY_CONFIRMED.md`; `docs/USB_BOOTEDOS.md` |

This stage is **not** returned by `AMDeviceEnterRecovery`. It is a later, independent confirmation.

---

## Exit path (not EnterRecovery; for contrast)

```
exit_recovery_once.c
  → MobileDevice recovery-mode APIs
    → AMRecoveryModeDeviceSetAutoBoot(true)  → RC=0
    → AMRecoveryModeDeviceReboot             → RC=0
  → observed state: still Recovery (no BootedOS)
```

Evidence: `evidence/exit_recovery_failed_redacted.txt`.
