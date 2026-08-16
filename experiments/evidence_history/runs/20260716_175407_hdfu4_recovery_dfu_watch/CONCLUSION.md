# CONCLUSION H-DFU-4 Soft (Recovery watch)

## Experiment
EnterRecovery → ~25s dwell → SoftExit, parallel dfu_pid_watch 120s @ 50ms.
PutIntoDFU: **nicht** aufgerufen.

## Ergebnis
**NEGATIV — kein 0x1227 im Soft-Fenster**

### Watch meta
start_utc=2026-07-16T15:54:07Z secs=120 interval_ms=50
seen_1227=0 end_utc=2026-07-16T15:56:07Z

### PID counts
```
 522 0x1281
5617 0x12B0
1184 none
```

### DFU hits
(none)

## Labels
- Soft EnterRecovery/Exit exponiert **kein** Consumer-USB-DFU — **bestätigt**
- Absolute Unmöglichkeit von DFU — **nicht** bewiesen (Factory/Restore offen)

## API
EnterRecovery rc=0 kAMDSuccess; SoftExit rc=0 FOUND 0x1281 SetAutoBoot+Reboot ok; Gerät nicht stuck.
