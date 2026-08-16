# CONCLUSION — G2 Recovery Matrix

## BEWIESEN
1. Service-Probe läuft nach jedem erkannten USB-PID-Wechsel (Protocol erfüllt).
2. AMDeviceEnterRecovery → kAMDSuccess auf AudioAccessory5,1.
3. Während USB-Disconnect-Fenster: NCM und CoreDevice-connected fallen weg; mDNS Resolve (AirPlay/RAOP/Companion/HAP) bleibt über WiFi.
4. Soft-Exit (SetAutoBoot+Reboot) brachte BootedOS `0x12B0` zurück — kein Finder nötig in diesem Lauf.

## WAHRSCHEINLICH
- Recovery `0x1281` war kurz präsent (exit tool FOUND_USB pid=0x1281), aber Matrix-Poll mit 2s Intervall sah meistens `none` (Reenumerate-Lücke).

## OFFEN / NÄCHSTER SCHRITT
- Engeres USB-Polling (≤200ms) + irecovery -q parallel, um 0x1281 stabil zu belegen (#18 härten).
- Matrix #21/#22 nur bei Bedarf; hier Soft-Exit OK.
- Browse/RTSP bleiben unter Mac-USB ohnehin off (G5b) — Recovery ändert das nicht messbar in diesem Lauf.
