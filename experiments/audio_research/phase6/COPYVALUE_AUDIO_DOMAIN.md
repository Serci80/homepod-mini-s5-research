# Phase 6 — `com.apple.mobile.audio` CopyValue (confirmed)

**Test-ID:** HOMEPOD-AUDIO-001-COPYVALUE-AUDIO-DOMAIN  
**Status:** CONFIRMED (operator live result)  
**Mode:** read-only · single domain · no SecureStart · no other domains

## Observed

| Field | Value |
|-------|-------|
| Domain | `com.apple.mobile.audio` |
| API | `AMDeviceCopyValue` |
| status | `OK` |
| keys | **0** |
| err_code | `0` |
| SWEEP_END | `rc=0` |

Evidence: `evidence/copyvalue_mobile_audio_confirmed/stdout_user_confirmed.txt`

## Negative finding (confirmed)

The Lockdown domain **`com.apple.mobile.audio` is queryable** (`status=OK`, `err_code=0`) but **publishes no visible values** (`keys=0`).

### What this proves
- Domain name is accepted by Lockdown on this HomePod BootedOS session
- Empty key set is a stable class of result (matches prior archived sweeps)

### What this does not prove
- That no audio hardware exists
- That a StartService named `com.apple.mobile.audio` exists (it does not in MobileDevice StartService string list)
- That microphone capture is available over USB/CoreDevice/MobileDevice

## Do not repeat

This exact domain CopyValue test is **closed** — do not re-run.
