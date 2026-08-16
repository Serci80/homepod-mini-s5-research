# hunt_1227 RESULT

- timestamp_utc: 2026-07-18T13:44:56Z
- out: `/Users/<USER>/Desktop/HomePod_Recovery_Research/evidence/runs/20260718_154224_hunt_1227_exec`
- mre: **ABSENT**
- seen_0x1227: **0**
- phase_c_rc: 1

## Verdict
**BELEGT:** Kein `0x1227` in Soft-Reboot / EnterRecovery / PutIntoDFU / SoftExit.

Ohne `libMobileRestoreInternalExtensions.dylib` + Astris/SWD-Fixture ist
`AMRestorableDevicePutIntoDFU` ein bestätigter No-Op (RC=0, PID unverändert).
Consumer-Desktop-Artefakte (usbliter8, LunaPod PutIntoDFU, irecovery) können
SecureROM-DFU nicht erzeugen — sie verlangen ihn nur bzw. stubben ihn.

## USB changes
```
2026-07-18T13:42:30Z CHANGE start -> 0x12B0 (bootedos)
2026-07-18T13:43:27Z CHANGE 0x12B0 -> none (other_none)
2026-07-18T13:43:32Z CHANGE none -> 0x1281 (recovery)
```
