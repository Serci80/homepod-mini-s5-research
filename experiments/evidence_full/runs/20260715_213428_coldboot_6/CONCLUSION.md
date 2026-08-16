# CONCLUSION Coldboot #6 (Mac-USB)

## BEWIESEN
Nach Kaltstart nur am Mac-USB:
- USB=`0x12B0` sink 500, NCM 2/1, CoreDevice connected — stabil
- **RTSP :7000 ok=0 sofort** (bereits `01_immediate_after_power`)
- Browse: kurz **1** unmittelbar nach Attach, ab Settle-Mid (~67s) und Sampler **0/4**
- Resolve AirPlay/RAOP + Companion/HAP bleiben 1

## Timing (neue Messaussage)
Gate auf Listener (:7000) greift **schneller** als Browse-Unterdrückung.
Reihenfolge: Mac-USB Attach → RTSP zu → (verzögert) Browse weg.

## Vs #5
#5 Kalt+Netzteil: Browse=1 RTSP=1
#6 Kalt+Mac: Browse→0 RTSP=0
