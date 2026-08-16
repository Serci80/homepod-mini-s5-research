# HOMEPOD-AUDIO-001 — Working Notes

**Datum:** 2026-07-12  
**Gerät live:** BootedOS USB PID `0x12B0` · CoreDevice `connected (no DDI)` · ProductType `AudioAccessory5,1`  
**Regeln:** keine Internetrecherche · kein Recovery/DFU/Restore · kein Brute-Force · keine Schreibaktionen

## Kurzfazit

Auf dem **HomePod ncm-1 RSD-Inventar** sind **keine** Audio-/Mikrofon-/Speech-Dienste sichtbar.  
Audio-bezogene Treffer sind entweder **Lockdown-Domains ohne Keys**, **Host-Mac-Dienste**, oder **Framework-/Prozess-Strings** ohne belegten StartService-Namen am Pod.

**Phase 4 SecureStart:** nicht ausgeführt (kein eindeutiger startbarer Audio-/Mic-Dienstname am HomePod).

Siehe: `docs/RESULT.md`

## Update 2026-07-12 Phase 5

USB-Interface-Test ausgeführt: BootedOS `0x12B0` zeigt Multiplexor + NCM only; **kein** USB-Audio-Interface.
Siehe `phase5/USB_INTERFACE_TEST.md`.

## Update Phase 6 (confirmed)

`com.apple.mobile.audio`: CopyValue OK, **keys=0** — domain empty (confirmed negative).  
Next StartService audio/mic candidate: **NONE** (`phase6/NEXT_CANDIDATE.md`).
