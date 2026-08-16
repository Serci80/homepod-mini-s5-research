# Evidence INDEX

Public evidence lives directly under `evidence/` (already redacted filenames).  
`evidence/private/` is gitignored and empty in this export.  
Raw runtime trees (if any) are not published here.

| File | SHA-256 | Source Test | Date | Purpose | Sensitive Data | Public Version | Related Claims |
|------|---------|-------------|------|---------|----------------|----------------|----------------|
| `recovery_success_redacted.txt` | `00f0013fb246bee6eba4dca99674a78e0c78058309d663ed5e3915b68d2c555a` | EnterRecovery Phase 2 send-once | 2026-07-11 | Connect / StartSession / EnterRecovery `kAMDSuccess` + `ENTER_RECOVERY_SENT=yes` | UDID redacted | `evidence/recovery_success_redacted.txt` | CLAIM: Enter API success; command sent · REPRO E1 |
| `enter_recovery_preflight_redacted.txt` | `8fd0b7756d6c6c2a4f603c12e4e52472204cfbecc3cfc3091a748218adda6d9a` | EnterRecovery Phase 1 preflight | 2026-07-11 | Read-only Lockdown GetValue; `ENTER_RECOVERY_SENT=no` | UDID redacted | `evidence/enter_recovery_preflight_redacted.txt` | CLAIM: Connect/Session · REPRO B1 C1 D1 |
| `enter_recovery_orchestrator_redacted.log` | `b8b336a7120a5608c707a8415f11b17c9d8afc51fbc8aa4be7a135b1ce8fcac7` | `homepod_enter_recovery_runtime_test.sh` | 2026-07-11 | Orchestrator Phase1/Phase2 timeline; host `rc=0` | Paths redacted | `evidence/enter_recovery_orchestrator_redacted.log` | CALL_GRAPH · REPRO D1 E1 |
| `exit_recovery_failed_redacted.txt` | `741070e12c6b0687fc63f24575e4ccd1014baf48b34ac9e9e4c73f5a45051da8` | Exit Recovery attempts | 2026-07-11/12 | SetAutoBoot+Reboot RC=0 stayed Recovery; irecovery class failure; Finder return path | already redacted | `evidence/exit_recovery_failed_redacted.txt` | CLAIM: software exit REFUTED · REPRO G1 H1 I1 |
| `coredevice_details_redacted.json` | `9f9cbd483209960538f7212ed9129d68fbd8fced2e77a745fe5e5040d5397dc7` | `devicectl device info details` | 2026-07-11 | CoreDevice identity/capabilities snapshot (parallel plane) | serial/UDID/UUID/path redacted | `evidence/coredevice_details_redacted.json` | BootedOS/CoreDevice context · not EnterRecovery send path |
| `companion_inventory_excerpt_redacted.md` | `796553deadd0afac8b53cd388efaab796d62ea465829c50c48003e929bc528a1` | TEST-003 companion browse | 2026-07-12 | Bonjour companion inventory excerpt | IPs/hostnames/names/MACs redacted | `evidence/companion_inventory_excerpt_redacted.md` | Network identity only · not required for Recovery entry claims |
| `cross_service_identity_excerpt_redacted.md` | `d06fde5f5c3cb0acbdf8faa8ed64f5128dbaccaae4bc0ef3b472141e2817f042` | TEST-004 cross-service map | 2026-07-12 | Companion/AirPlay/RAOP/HAP identity relationships | identifiers redacted | `evidence/cross_service_identity_excerpt_redacted.md` | Network identity only · not required for Recovery entry claims |

### Raw evidence

| Location | Status | Notes |
|----------|--------|-------|
| Original `phase2_enter_recovery.txt` / runtime export dirs | not published in this repo | Public content represented by `recovery_success_redacted.txt` + orchestrator log |
| `evidence/private/` | empty / gitignored | Do not place public claims on private trees |
| `screenshots/` | **local only / gitignored** | Finder recovery UI; cite `docs/RECOVERY_CONFIRMED.md` publicly |

### Empty files

None of the public evidence files above are EMPTY (all non-zero bytes). Do not cite empty files if added later without re-hashing.

### Notes

- Relative paths only; no `/Users/<USER> host paths in this index.
- SHA-256 computed after final redaction pass.
- Recovery entry claims prefer MobileDevice evidence rows (`recovery_success_*`, preflight, orchestrator, exit failed). Companion/cross-service rows are ancillary.
