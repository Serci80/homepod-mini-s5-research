# CONCLUSION Matrix #7 Attach während Consumer

## BEWIESEN
- Power-Consumer: USB=none Browse=1 RTSP=1
- Nach Mac-Attach: RTSP=0 ab erstem Attach-Sample
- Browse bleibt kurz 1, fällt verzögert auf 0 (siehe rows)
- Resolve/Companion/HAP bleiben

## Entscheidungskette (Timing)
Mac-USB Attach-Ereignis → (sofort) RTSP listen weg → (verzögert) Browse Advertising weg

Rows:
00_baseline utc=2026-07-15T19:58:57Z usb=0x12B0 browse=0 rtsp=0
01_power_consumer utc=2026-07-15T20:03:20Z usb=none browse=1 rtsp=1
02_attach_01 utc=2026-07-15T20:05:32Z usb=0x12B0 browse=1 rtsp=0
02_attach_02 utc=2026-07-15T20:06:02Z usb=0x12B0 browse=1 rtsp=0
02_attach_03 utc=2026-07-15T20:06:34Z usb=0x12B0 browse=0 rtsp=0
02_attach_04 utc=2026-07-15T20:07:04Z usb=0x12B0 browse=0 rtsp=0
02_attach_05 utc=2026-07-15T20:07:33Z usb=0x12B0 browse=0 rtsp=0
02_attach_06 utc=2026-07-15T20:08:03Z usb=0x12B0 browse=0 rtsp=0
02_attach_07 utc=2026-07-15T20:08:36Z usb=0x12B0 browse=0 rtsp=0
02_attach_08 utc=2026-07-15T20:09:06Z usb=0x12B0 browse=0 rtsp=0
03_final utc=2026-07-15T20:09:35Z usb=0x12B0 browse=0 rtsp=0