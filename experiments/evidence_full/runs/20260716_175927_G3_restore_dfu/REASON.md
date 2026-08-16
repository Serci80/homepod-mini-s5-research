# REASON — offizielles restore + DFU-Watch (Plan C / H-DFU-1)

**Freigabe:** docs/INVASIVE_AUTO_ESCALATION.md (2026-07-15, dauerhaft)
**Accept:** I ACCEPT RESTORE RISK — vorab erteilt via --autonomous-freigabe
**Richtung:** User-Auswahl Plan C (2026-07-16)

## Warum jetzt
1. Nichtinvasive Matrix + Soft-Recovery ausgeschöpft.
2. G3 Update (#21) Persistenz: Mac-USB-Gate bleibt (RTSP=0) — Update trennt Policy nicht.
3. H-DFU-4 Soft negativ (kein `0x1227` bei EnterRecovery/SoftExit).
4. Höchster verbleibender Gain: Matrix **#22** Restore + Beobachtung Restore-Zwischenphase auf Consumer-DFU (`0x1227`) mit 50 ms Poll (H-DFU-1).

## Methode
1. BEFORE Snapshot + Probe
2. Parallel: `dfu_pid_watch` (50 ms) über gesamte Finder-Restore-Dauer
3. Finder **HomePod wiederherstellen** (offizielle Apple-Firmware)
4. AFTER + Post-Matrix Mac; Power/Mac2 nach Operator-Cue

Kein unsigned Flash. Kein PutIntoDFU. Kein usbliter8 am Gerät.
