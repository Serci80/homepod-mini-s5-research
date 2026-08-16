# Nächster logischer Schritt nach Internal-`0x1227`-Probe

**Stand:** 2026-07-18 · Run `evidence/runs/20260718_155114_internal_1227/`

## Live-Ergebnis (Apple-intern, am mini)

| API / Beobachtung | Wert | Label |
|-------------------|------|--------|
| `MREPutIntoDFU` / `MREAstrisCreateConnection` | **NULL** | BELEGT |
| EnterRecovery | OK → USB `0x1281` | BELEGT |
| `AMRestorableDeviceCopySerialDeviceSWDName` | **NULL** | BELEGT — kein SWD-Fixture |
| `Copy/GetDFUModeDevice` vor/nach PutIntoDFU | **NULL** | BELEGT |
| `AMRestorableDevicePutIntoDFU` | RC=0, PID bleibt `0x1281` | BELEGT No-Op |
| USB `0x1227` | **0 Treffer** | BELEGT |

`EnableExtraDFUDevices` live: **SIGBUS** (ABI unsicher) — nicht erneut aufrufen.

## Soft/Internal Exhaustion

Consumer-Host + MobileDevice-Private-APIs ohne AppleInternal-MRE reichen **nicht** für SecureROM-DFU.

## Nächster Schritt (Gain-Ranking)

1. **Hardware / Pinout (höchster Gain)**  
   SWD/Astris am B520 finden (Boardview/Teardown-Mapping). Ohne SWD-Name bleibt PutIntoDFU stub.

2. **AppleInternal MRE beschaffen** (nur wenn legal verfügbar)  
   `libMobileRestoreInternalExtensions.dylib` + kompatibles Astris — dann PutIntoDFU erneut.

3. **Nicht mehr wiederholen (negativ belegt)**  
   PutIntoDFU-Replay, SoftExit-Watch, Finder-Restore-Watch, Pad-DMM ohne Pinout.

4. **usbliter8** erst wenn Gate `0x1227` + CPID `0x8006` offen.
