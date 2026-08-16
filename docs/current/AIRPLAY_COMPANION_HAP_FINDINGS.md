# AirPlay / Companion / HAP

Konsolidiert aus Companion-Inventory, Cross-Service-Identity und Netzwerk-Probe.

## Dienste (typisch, BootedOS WLAN)

- AirPlay / AirTunes (`_airplay._tcp`, `_raop._tcp`) — srcvers historisch `950.7.1`
- Companion Link (`_companion-link._tcp`)
- HomeKit HAP (`_hap._tcp`) u. a. Sensor-TXT
- Bonjour Sleep Proxy vorhanden — **kein** Beleg als HomePod-Sleep-Befehl

## Identität

- Mini: ProductType `AudioAccessory5,1`
- Apple TV im selben Netz: anderes ProductType / andere IP
- Cross-Service-Matching über Name/TXT/IP möglich (siehe IDENTITY_GRAPH)

## Benigne Probes (historisch freigegeben)

- TCP/HTTP/RTSP/TLS zu lokaler Mini-IP: AirTunes-Antwort, RTSP OPTIONS 200, TLS :853
- Keine OTA-Signale in reinem Bonjour-Baseline
