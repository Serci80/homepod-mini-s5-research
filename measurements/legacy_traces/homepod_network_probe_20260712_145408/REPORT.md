# HomePod mini Netzwerk-Probe

**Zeit:** 2026-07-12 14:54–15:00 CEST  
**Host:** MacBook Air · Interface **en0 (Wi‑Fi)** · IP **<PRIVATE_IP>/24**  
**Methode:** nur lokal (Bonjour/ARP/Ping/nmap Connect) · keine Anmeldung · kein Restore · keine Exploits

---

## A. Identifizierter HomePod mini

| Feld | Wert |
|------|------|
| **Bonjour-Name (AirPlay)** | `<DEVICE_NAME>` |
| **Modell** | **`AudioAccessory5,1`** (HomePod mini) |
| **Hostname** | `<DEVICE_NAME>-F434F0779F9A.local` |
| **IPv4** | **`<PRIVATE_IP>`** |
| **IPv6** | `fe80::87a:61df:cca2:c6a2%en0`; `fdc8:1f49:e6f7:438a:6:fdb3:bc21:1735`; `fdc8:1f49:e6f7:438a:1c4d:e9dd:c00d:340b` |
| **MAC (ARP / Hostname)** | **`<MAC_ADDRESS>`** (Hostname-Suffix `F434F0779F9A`) |
| **AirPlay deviceid** | `<MAC_ADDRESS>` |
| **btaddr (TXT)** | `<MAC_ADDRESS>` |
| **osvers** | `26.5` |
| **srcvers / AirTunes** | `950.7.1` |
| **Sicherheit der Zuordnung** | **98 %** |

### Abgrenzung (ausdrücklich ausgeschlossen)

| Bonjour-Name | Modell | Hostname | IP | Rolle |
|--------------|--------|----------|-----|------|
| **<DEVICE_NAME>** | `AppleTV14,1` | `<DEVICE_NAME>.local` | `<PRIVATE_IP>` | Apple TV |
| **Samuel** | `AppleTV14,1` | `Samuel.local` | (nicht als HomePod) | Apple TV |

Drei AirPlay-Läufe (Run1–3, Abstand ≥10 s): `<DEVICE_NAME>` jedes Mal sichtbar; nie als AppleTV angenommen.

---

## B. Sichtbare Dienste (HomePod `<PRIVATE_IP>`)

### Bonjour

| Diensttyp | Instanz | Port | Protokoll | Auffällige TXT / Funktion |
|-----------|---------|------|-----------|---------------------------|
| `_airplay._tcp` | <DEVICE_NAME> | **7000** | TCP | `model=AudioAccessory5,1`, `osvers=26.5`, `srcvers=950.7.1`, `features=…` → AirPlay-Empfang |
| `_raop._tcp` | `E66BF76214D9@<DEVICE_NAME>` | **7000** | TCP/UDP | `am=AudioAccessory5,1`, `vs=950.7.1`, `ov=26.5` → AirPlay-Audio (RAOP) |
| `_companion-link._tcp` | <DEVICE_NAME> | **49153** | TCP | `rpMd=AudioAccessory5,1`, `rpVr=715.2` → Companion / Continuity-Link |
| `_hap._tcp` | HomePodSensor 138543 | **65204** | TCP | `md=HomePod`, `ci=10`, Host = HomePod → HomeKit Accessory Protocol (Sensor) |

### nmap (`-Pn -sT -sV --version-light --top-ports 300`)

| Port | State | Hinweis |
|------|-------|---------|
| **5000/tcp** | open | rtsp (AirPlay-Familie) |
| **7000/tcp** | open | rtsp / AirPlay+RAOP |
| **7100/tcp** | open | HTTP `403` · `Server: AirTunes/950.7.1` |
| **49152/tcp** | open | tcpwrapped |
| **49153/tcp** | open | Companion-Link (Bonjour) |

Nicht in Top-300 gesehen / geschlossen: u. a. klassische Diagnose-/SSH-/Restore-Ports. HAP-Port **65204** liegt außerhalb Top-300 (nur via Bonjour bekannt).

### Nicht dem HomePod zugeordnet

| Dienst | Ziel | Bemerkung |
|--------|------|-----------|
| `_homekit._tcp` `9F9FC6E3-…` | `Samuel.local:57666` | Apple TV / Home-Hub, **nicht** HomePod |
| `_sleep-proxy._udp` | diverse | Sleep Proxy vorhanden; kein Beleg als HomePod-exklusiv in diesem Lauf |

---

## C. Interessante Erkenntnisse für Luna

| Frage | Befund |
|-------|--------|
| **Nur Audio senden?** | Öffentlich sichtbar ist **AirPlay/RAOP-Empfang** (Medien **zum** Pod). Kein öffentlicher „Mikrofon-Stream“-Dienst. |
| **Mikrofon / Audioeingang?** | **Kein** separat benannter Mikrofon-/Aufnahme-Service in Bonjour. Sprach-/Siri-Pfad ist nicht als offener Netzwerkdienst sichtbar. |
| **Diagnose?** | Kein klarer Diagnose-/Crash-Reporter-Port in Top-300. |
| **Companion?** | **Ja** — `_companion-link._tcp` Port **49153**, `rpMd=AudioAccessory5,1`. |
| **HomeKit?** | **Ja** — `_hap._tcp` `HomePodSensor …` auf dem HomePod-Host (Port 65204). |
| **Restore?** | **Kein** Restore-/DFU-/usbmux-Dienst über WLAN sichtbar (erwartet: nur USB/Host-Tools). |
| **Sinnvollster nächster passiver Weg** | 1) TXT/`features`-Bits von AirPlay weiter auswerten · 2) Companion-Link nur **passiv** beobachten (kein Pairing) · 3) bei USB-Anschluss weiterhin nur lesende Lockdown/CoreDevice-Inventare (wie bisher) · **kein** Restore. |

**Hinweis Name:** AirPlay heißt noch **„<DEVICE_NAME>“**, obwohl neu als „<DEVICE_NAME>“ eingerichtet; Hostname ist `<DEVICE_NAME>-F434F0779F9A`. `<DEVICE_NAME>.local` = Apple TV.

---

## D. Rohdatenpfad

`/Users/<USER>/Desktop/homepod_network_probe_20260712_145408/`

Wichtige Dateien: `03_L_airplay_<DEVICE_NAME>_2.txt`, `07_L_companion_<DEVICE_NAME>_2.txt`, `07_L_hap_HomePodSensor.txt`, `04_G_<DEVICE_NAME>-F434F0779F9A.txt`, `10_nmap_top300.txt`, `09_arp_final.txt`.
