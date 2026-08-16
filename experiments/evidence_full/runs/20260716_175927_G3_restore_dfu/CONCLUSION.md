# CONCLUSION — G3 Restore + DFU-Watch (Plan C / H-DFU-1)

**Run:** `20260716_175927_G3_restore_dfu`  
**Watch:** `20260716_180016_dfu_pid_watch` (50 ms, ~11.5 min bis CUE)

## H-DFU-1: Consumer-DFU in Restore-Zwischenphase?

| PID | Beobachtet | Label |
|-----|------------|-------|
| `0x12B0` BootedOS | ja (Start + Ende) | ✔ |
| `0x1281` Recovery | ja (~16:04:59–16:05:13Z) | ✔ |
| `0x12AC` RestoreOS | ja (~16:05:22–16:10:46Z, ~5.4 min) | ✔ |
| `0x1227` DFU | **nein** (0 Treffer fein+grob) | ✔ negativ |

**Verdict H-DFU-1:** Offizieller Finder-Restore exponiert **kein** sichtbares Consumer-USB-DFU (`0x1227`) bei 50 ms Poll über Recovery→RestoreOS→BootedOS.  
Absolute Unmöglichkeit von DFU bleibt ❓ (Factory/MRE).

### Timeline (interesting PIDs)
```
16:00:16  0x12B0
16:04:59  0x1281
16:05:22  0x12AC
16:11:31  0x12B0
```

### Fine counts (partial, killed at CUE)
```
24274 0x12B0
16406 0x12AC
 7064 none
  375 0x1281
    0 0x1227
```

## Matrix #22 / #23 — Service nach Restore (Mac-USB)

| Phase | USB | Browse | RTSP :7000 |
|-------|-----|--------|------------|
| BEFORE | 0x12B0 | 0 | 0 |
| AFTER  | 0x12B0 | 0 | 0 |
| post_mac_01+ | 0x12B0 | 0 | 0 |

Build laut Snapshot weiterhin AudioAccessory5,1 **26.5 / 23L471**.  
Mac-USB-Gate **persistiert nach Restore** (wie nach Update) — RTSP bleibt zu.

## Labels
- #22 Restore ausgeführt (Operator Finder) — ✔  
- #23 Zustand direkt danach (Mac): Gate unverändert — ✔  
- H-DFU-1 Restore-Fenster: kein `0x1227` — ✔ negativ  
- Post Power / Mac2: **SKIP** — Power-A/B bereits G5b/coldboot/#7 BEWIESEN; Operator STOP 2026-07-16; siehe `docs/RESEARCH_PLAN.md`

## Nächste Phase
Nicht Power-A/B. Leitfrage → **H-PROP-1 Fremdhost-Enumeration** (+ parallel H-IPSW-1).
