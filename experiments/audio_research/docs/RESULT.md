# HOMEPOD-AUDIO-001 — Result

## Phase status

| Phase | Result |
|-------|--------|
| 1–3 Local service hunt | No HomePod audio/mic StartService name |
| 4 SecureStart | skipped (no candidate) |
| 5 USB interfaces | Multiplexor + NCM only; **no USB Audio class** |
| 6 `com.apple.mobile.audio` CopyValue | **CONFIRMED: OK, keys=0** (domain empty) |

## Confirmed negative — Lockdown audio domain

`com.apple.mobile.audio` is **queryable** via `AMDeviceCopyValue` but **publishes no visible values** (`keys=0`, `err_code=0`).

Evidence: `evidence/copyvalue_mobile_audio_confirmed/stdout_user_confirmed.txt`  
Doc: `phase6/COPYVALUE_AUDIO_DOMAIN.md`

## Next Audio/Mic service candidate

**NONE** — no remaining locally proven HomePod **service** name is audio/mic-related.  
See `phase6/NEXT_CANDIDATE.md`.

## MIKROFONPFAD

**offen** (hardware unknown) with **strong local negatives**:
- no audio-named RSD/Mux StartService on HomePod
- no USB Audio interface on BootedOS `0x12B0`
- audio Lockdown domain empty
