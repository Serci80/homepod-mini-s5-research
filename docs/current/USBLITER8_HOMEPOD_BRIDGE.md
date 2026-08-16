# LUNA ↔ usbliter8 Bridge

**Ziel:** usbliter8 als potenzielles DFU/checkm8-Werkzeug für HomePod mini (`CPID 0x8006`) einordnen, ohne HomePod-Forschung neu zu starten.

## Status-Brücke

| Komponente | Status | Label |
|------------|--------|-------|
| SoC-Match t8006 / 0x8006 | Exploit-Config existiert | ✔ |
| USB-Host-Stack (PIO) | lauffähiges Design im Tree | ✔ |
| RP2350 vs RP2040 | Reliability, nicht Absolutpflicht | ✔ / siehe `USBLITER8_REQUIREMENTS.md` |
| Gerät in DFU `0x1227` | auf Forschungsgerät nie beobachtet | ✔ Blocker |
| Recovery `0x1281` | erreichbar (EnterRecovery) | ✔ ungleich DFU |

## Hypothesen (zu testen) — aktualisiert

| ID | Hypothese | Status |
|----|-----------|--------|
| H-DFU-1 | Finder Restore-Zwischenphase zeigt kurz `0x1227` | **NEGATIV** — Run `20260716_175927_G3_restore_dfu`: Recovery+RestoreOS gesehen, **0× 0x1227** @ 50 ms |
| H-DFU-2 | Soft USB/Lockdown-Sequenz triggert DFU | **schwach** — PutIntoDFU bereits No-Op |
| H-DFU-3 | Factory MRE + SWD/Astris nötig für PutIntoDFU | ⚠ plausibel (MRE-Doku), hier nicht testbar |
| H-DFU-4 | HomePod exponiert **kein** Consumer-USB-DFU | ⚠ offene Meta-Hypothese (`CHATGPT_PROJECT_STATUS` H1) |
| H-ARCH-1 | `usb_host_api` ermöglicht Backend-Wechsel | Design: `source/usb_host_api.h` |

**Aktive Richtung:** H-DFU-4 beweisen oder widerlegen (Beobachtung, nicht PutIntoDFU-Wiederholung) + ARCH-1 vorbereiten.

## Verworfene Irrwege (nicht wiederholen)

- ❌ „HomePod braucht RP2350 weil nur der USB kann“ — Code zeigt RP2040-Pfad.  
- ❌ „usbliter8 auf BootedOS `0x12B0` anwenden“ — Identify verlangt DFU `0x1227`.  
- ❌ HomePod-Matrix #1–#11 / RTSP-Gate nochmal von Null — bereits belegt; nur DFU-Lücke ist neu relevant.  
- ❌ `AMRestorableDevicePutIntoDFU` auf Consumer-Mac → **confirmed_noop_without_MRE** (`LunaPod_Export`, PutIntoDFU-Runtime 2026-07-11; PID blieb Recovery/BootedOS).  
- ❌ DFU-Hulk-Sweep (Touch/Power) → kein `0x1227` (bereits dokumentiert).  
- ❌ RP2350 am Gerät als „Rammbock“ **bevor** DFU belegt ist (`CHATGPT_PROJECT_STATUS`: gesperrt bis DFU).

## Baseline 2026-07-16

`evidence/runs/20260716_174813_dfu_pid_watch` — 15 s BootedOS: nur `0x12B0` / kurz `none`, **seen_1227=0**.


### 2026-07-16 H-DFU-4 Soft
Run `20260716_175407_hdfu4_recovery_dfu_watch`: 50ms×120s während EnterRecovery/SoftExit — **0× 0x1227**.
Siehe `docs/H_DFU4_CONSUMER_DFU.md`.
