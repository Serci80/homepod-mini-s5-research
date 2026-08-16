# HomePod mini — Netzwerk-Scan (passiv)

**Datum:** 2026-07-11T20:36–20:43Z (UTC) / 22:36–22:43 (Lokal)  
**Methode:** `dns-sd`, `ping`, `nc`, `curl` (read-only), `nmap -sT -sV -Pn` — **keine** Pairing-/Auth-/Exploit-Versuche  
**Rohdaten:** `exports/network_scan_20260711/`

---

## 1. Identifiziertes Gerät

| Feld | Wert |
|------|------|
| Anzeigename (AirPlay) | **<DEVICE_NAME>** |
| Modell | **`AudioAccessory5,1`** (HomePod mini) |
| mDNS-Host | `<DEVICE_NAME>-F434F0779F9A.local` |
| IPv4 (WLAN, en0) | **`<PRIVATE_IP>`** |
| MAC | `<MAC_ADDRESS>` |
| Projekt-UDID (USB) | `<REDACTED_DEVICE_ID>` |

**Hinweis:** `<DEVICE_NAME>.local` → `<PRIVATE_IP>` war zum Scan-Zeitpunkt **nicht pingbar** (ARP incomplete). Frühere Bonjour-Logs ordneten **`<PRIVATE_IP>`** dem gleichen Gerät zu (USB-NCM + WLAN).

---

## 2. Bonjour-Dienste

| Typ | Instanz | Ziel | Port |
|-----|---------|------|------|
| `_airplay._tcp` | <DEVICE_NAME> | <DEVICE_NAME>-F434F0779F9A.local | 7000 |
| `_raop._tcp` | 66721CA2BAB6@<DEVICE_NAME> | … | 7000 |
| `_hap._tcp` | HomePodSensor 138543 | … | 57534 |
| `_companion-link._tcp` | <DEVICE_NAME> | … | 49153 |
| `_sleep-proxy._udp` | 70-35-60-63.1 <DEVICE_NAME> | … | 59816 (UDP, Bonjour) |
| `_meshcop._udp` | <DEVICE_NAME> | … | 49153 |
| `_srpl-tls._tcp` | <DEVICE_NAME> | … | 853 |
| `_trel._udp` | 8e73584b4a1930e6 | (Thread) | — |

Weitere Geräte im Netz: Apple TV „Samuel“ / „<DEVICE_NAME>“ (`AppleTV14,1`) — **nicht** der HomePod mini.

---

## 3. AirPlay / RAOP

| Feld | Wert |
|------|------|
| `model` | `AudioAccessory5,1` |
| `protovers` | **1.1** |
| `srcvers` | **950.7.1** |
| `osvers` | **26.5** |
| `deviceid` | `<MAC_ADDRESS>` |
| `features` | `0x4A7FCA00,0x3C356BD0` |
| Server-Banner (TCP 7000) | **`AirTunes/950.7.1`** |
| RTSP `Public` | ANNOUNCE, SETUP, RECORD, PAUSE, … POST, GET, PUT |

`GET /info` auf Port 7000 liefert **binary plist** (Gerätename „<DEVICE_NAME>“, Feature-Flags, Sender-IP).

---

## 4. HomeKit (HAP)

TXT (`HomePodSensor 138543`):

| Key | Wert |
|-----|------|
| `md` | **HomePod** |
| `pv` | **1.1** |
| `c#` | 2 |
| `ff` | 2 |
| `ci` | 10 |
| `id` | `<MAC_ADDRESS>` |
| `sf` | 0 |

HTTP `:57534` → **`470 Connection Authorization Required`** (Pairing erforderlich — nicht versucht).

---

## 5. Companion-Link / Thread

**Companion-Link** (`rpMd=AudioAccessory5,1`, `rpVr=715.2`, Port 49153).

**Thread / OpenThread:** `_meshcop._udp`, `_srpl-tls._tcp` (Port **853**, Domain `openthread.thread.home.arpa`).

TLS-Zertifikat Port 853: **`com.apple.dnssd-proxy`** (Apple self-signed).

---

## 6. Offene TCP-Ports (nmap + nc)

| Port | Status | Dienst / Banner |
|------|--------|-----------------|
| **7000** | offen | AirPlay/RAOP — `AirTunes/950.7.1`, RTSP+HTTP |
| **853** | offen | TLS — Apple dnssd-proxy / SRPL |
| **49152** | offen | tcpwrapped |
| **49153** | offen | Companion / MeshCoP (kein HTTP-Banner) |
| **57534** | offen | HomeKit HAP — HTTP 470 ohne Auth |
| **62078** | offen | tcpwrapped (curl: connection reset) |
| 80, 443, 22 | geschlossen | — |
| 49156, 59816, 32498 | geschlossen | (59816 nur UDP laut Bonjour) |

**Vollscan 1000 TCP-Ports:** alle **filtered** (Apple-Firewall — nur Bonjour-bekannte Ports antworten gezielt).

---

## 7. UDP

`nmap -sU` und OS-Detection (`-O`) **ohne root nicht ausführbar**. Bonjour kündigt u. a. `_sleep-proxy._udp` und `_trel._udp` an; kein vollständiger UDP-Portscan.

---

## 8. Auffälligkeiten

1. **Kein klassisches HTTP/HTTPS** auf 80/443 — Steuerung über AirPlay/HAP/Companion.
2. **Port 7000** kombiniert RTSP (RAOP) und HTTP (AirPlay) — Standard Apple.
3. **nmap-Fehlidentifikation** Port 57534 als „IKEA Tradfri“ — tatsächlich **HomeKit HAP**.
4. **`<DEVICE_NAME>.local` / <PRIVATE_IP>`** — stale oder nur anderer Interface-Zustand; **aktiver HomePod mini auf .200**.
5. **Keine `_remoted._tcp`** für den mini auf WLAN (früher nur USB-NCM `ncm`).

---

## 9. Interessante Endpunkte (read-only, weiter)

| Endpunkt | Protokoll | Hinweis |
|----------|-----------|---------|
| `:7000/info` | HTTP → bplist | Geräte-Features, MAC, Modell |
| `:7000/server-info` | HTTP | (leer ohne AirPlay-Client-Header) |
| `:57534` | HAP/TLS | Pairing nötig |
| `:853` | TLS/SRPL | Thread-Infrastruktur |
| `:49153` | Companion | Continuity/Companion-Link |
| Bonjour TXT | mDNS | AirPlay-Features, HomeKit-Setup-Hash |

---

## 10. Scan-Limitierungen

- Kein Root → kein `-O`, kein `-sU` vollständig
- Keine Authentifizierung / kein HomeKit-Pairing
- Gerät unverändert gelassen
