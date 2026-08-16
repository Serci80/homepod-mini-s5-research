# CONCLUSION Coldboot #5 (Netzteil)

## BEWIESEN
Nach echtem Kaltstart nur am Netzteil:
- USB=none, NCM=0, CoreDevice=available
- AirPlay/RAOP **Browse=1**, Resolve=1, flags=0x180404
- **RTSP :7000 ok=1** (sofort nach READY und über Settle/Sampler)
- Companion/HAP Resolve=1

Vs PRE (Mac-USB): Browse=0, RTSP=0, USB=0x12B0, NCM=2, CD=connected

Sampler timeline Browse sum≈4/4

## Bedeutung
Kalter Boot am Netzteil stellt Consumer-AirPlay-Listener wieder her — konsistent mit Power-only G5b, jetzt inkl. Stromkreis-Reset.

## Next
#6 Kaltboot Mac-USB
