# HomePod Bonjour-Bericht — <DEVICE_NAME>.local (USB-NCM)

**Datum:** 2026-07-10 13:26:39–13:32:20 (UTC+2)  
**Projekt:** LunaPod_Export  
**Diagnoseart:** passiv / normale Bonjour-Dienstabfragen (`dns-sd`) sowie lokale Nachbar-/Resolverdaten  
**Zeitstempel der Logs:** `20260710_132639`

Bekannte Ausgangsdaten: Interface `en11`, lokal `<PRIVATE_IP>`, Peer `<PRIVATE_IP>`, Hostname `<DEVICE_NAME>.local`.

---

## 1. Interface-Zuordnung

Aus `dns-sd -G v4v6 <DEVICE_NAME>.local` (Adress-Suffixe `%en11` / `%en12` / `%en0`):

| dns-sd IF | Interface | Beleg |
|-----------|-----------|-------|
| 21 | en11 | IPv6 mit `%en11`; IPv4 `<PRIVATE_IP>` |
| 22 | en12 | IPv6 mit `%en12`; IPv4 `No Such Record` |
| 11 | en0 | IPv6 mit `%en0`; IPv4 `<PRIVATE_IP>` |

---

## 2. Hostname-Auflösung (`dns-sd -G v4v6 <DEVICE_NAME>.local`)

| Hostname | IF | Adresse | TTL / Hinweis |
|----------|----|---------|---------------|
| `<REDACTED_NAME>.local.` | 21 (en11) | `<PRIVATE_IP>` | 4500 |
| `<REDACTED_NAME>.local.` | 21 (en11) | IPv6 Link-Local `[REDACTED-IPV6-LL]%en11` | 4500 |
| `<REDACTED_NAME>.local.` | 22 (en12) | IPv6 Link-Local `[REDACTED-IPV6-LL]%en12` | 4500 |
| `<DEVICE_NAME>.local.` | 22 (en12) | `0.0.0.0` | No Such Record |
| `<REDACTED_NAME>.local.` | 11 (en0) | `<PRIVATE_IP>` | 4500 |
| `<REDACTED_NAME>.local.` | 11 (en0) | IPv6 Link-Local / ULA (geschwärzt) | 4500 |

---

## 3. Nachbartabelle / Route (USB-NCM-Peer)

| Befehl | Ergebnis |
|--------|----------|
| `arp -n <PRIVATE_IP>` | Peer auf `en11`, MAC `[REDACTED-MAC]` |
| `route -n get <PRIVATE_IP>` | `interface: en11`, `mtu: 1500`, Flags `<UP,HOST,DONE,LLINFO,STATIC,b016,WASCLONED>` |

---

## 4. Angekündigte Diensttypen

### 4.1 Meta-Browse (`dns-sd -B _services._dns-sd._udp local.`)

Diensttypen mit Treffer auf IF 21 (en11) und/oder IF 22 (en12):

| Diensttyp | IF 21 (en11) | IF 22 (en12) |
|-----------|--------------|--------------|
| `_airplay._tcp` | ja | ja |
| `_raop._tcp` | ja | ja |
| `_companion-link._tcp` | ja | ja |
| `_hap._tcp` | ja | ja |
| `_sleep-proxy._udp` | ja | ja |
| `_trel._udp` | ja | ja |
| `_meshcop._udp` | ja | ja |
| `_srpl-tls._tcp` | ja | ja |
| `_remoted._tcp` | nein | ja |

### 4.2 Instanz-Browse (gefunden, mit Bezug zu <REDACTED_NAME> / HomePod)

| Diensttyp | Instanzname | IF mit Add |
|-----------|-------------|------------|
| `_companion-link._tcp` | `<REDACTED_NAME>` | 21, 22, 11 |
| `_hap._tcp` | `HomePodSensor 138543` | 21, 22, 11 |
| `_sleep-proxy._udp` | `70-35-60-63.1 <REDACTED_NAME>` | 21, 22, 11 |
| `_meshcop._udp` | `<REDACTED_NAME>` | 21, 22, 11 |
| `_srpl-tls._tcp` | `<REDACTED_NAME>` | 21, 22, 11 |
| `_trel._udp` | `d6bf49526df9f15d` | 21, 22, 11 |
| `_remoted._tcp` | `ncm` | 22 |

### 4.3 AirPlay / RAOP

| Abfrage | Ergebnis |
|---------|----------|
| Browse `_airplay._tcp` Instanz `<REDACTED_NAME>` | nicht gefunden |
| Browse `_raop._tcp` Instanz `<REDACTED_NAME>` | nicht gefunden |
| `dns-sd -L <REDACTED_NAME> _airplay._tcp local.` | keine Ausgabe (15 s) |
| `dns-sd -L <REDACTED_NAME> _raop._tcp local.` | keine Ausgabe (15 s) |

Auf IF 21/22 erschienen beim AirPlay/RAOP-Browse andere Instanzen (u. a. `MacBook Air von <USER> (2)`), nicht `<REDACTED_NAME>`.

---

## 5. Lookup-Ergebnisse (`dns-sd -L`) — Hostname, Port, TXT

Hinweis: `dns-sd -L` meldete bei den meisten Diensten **interface 11** (en0), obwohl der Browse dieselben Instanzen auch auf IF 21/22 zeigte. Ausnahme: `_remoted` / `ncm` → interface 22 (en12).

### 5.1 `<REDACTED_NAME>` / `_companion-link._tcp`

| Feld | Wert |
|------|------|
| Hostname | `<REDACTED_NAME>.local.` |
| Port | 49153 |
| Interface (Lookup) | 11 |
| TXT | `rpMac=2 rpHN=f2a2ba23eb96 rpFl=0x6279A rpHA=03d5ab98cbfa rpMd=AudioAccessory5,1 rpVr=715.2 rpAD=cb5f060e26af rpHI=f05ce3314644 rpBA=[REDACTED-MAC]` |

### 5.2 `HomePodSensor 138543` / `_hap._tcp`

| Feld | Wert |
|------|------|
| Hostname | `<REDACTED_NAME>.local.` |
| Port | 57552 |
| Interface (Lookup) | 11 |
| TXT | `c#=2 ff=2 id=[REDACTED-MAC] md=HomePod pv=1.1 s#=1375 sf=0 ci=10 sh=UoMR6Q==` |

### 5.3 `70-35-60-63.1 <REDACTED_NAME>` / `_sleep-proxy._udp`

| Feld | Wert |
|------|------|
| Hostname | `<REDACTED_NAME>.local.` |
| Port | 50383 |
| Interface (Lookup) | 11 |
| TXT | nicht ermittelt (keine TXT-Zeile in der Ausgabe) |

### 5.4 `ncm` / `_remoted._tcp`

| Feld | Wert |
|------|------|
| Hostname | `<REDACTED_NAME>.local.` |
| Port | 57549 |
| Interface (Lookup) | 22 (en12) |
| TXT | nicht ermittelt (keine TXT-Zeile in der Ausgabe) |

### 5.5 `<REDACTED_NAME>` / `_meshcop._udp`

| Feld | Wert |
|------|------|
| Hostname | `<REDACTED_NAME>.local.` |
| Port | 49153 |
| Interface (Lookup) | 11 |
| TXT | `rv=1 vn=Apple mn=BorderRouter nn=MyHome10 … tv=1.3.0 … vp=1 … dn=DefaultDomain` (Binäranteile in Rohlogs; Anzeige unvollständig/gestört) |

### 5.6 `<REDACTED_NAME>` / `_srpl-tls._tcp`

| Feld | Wert |
|------|------|
| Hostname | `<REDACTED_NAME>.local.` |
| Port | 853 |
| Interface (Lookup) | 11 |
| TXT | `dn=openthread.thread.home.arpa. pid=76728eaf8c81d0bd did=8ff4fa4b85a51b57 xpanid=263f7ed35c0d4753 priority=64` |

### 5.7 `d6bf49526df9f15d` / `_trel._udp`

| Feld | Wert |
|------|------|
| Hostname | `<REDACTED_NAME>.local.` |
| Port | 56240 |
| Interface (Lookup) | 11 |
| TXT | `xa=… xp=…` (Binäranteile in Rohlogs) |

---

## 6. `scutil --dns`

| Feld | Wert |
|------|------|
| mdns in Resolver-Optionen | vorhanden (`options : mdns` in mehreren Resolver-Blöcken) |
| Explizite Zuordnung <REDACTED_NAME> ↔ en11 | nicht ermittelt |

---

## 7. Nicht ermittelt

| Wert | Status |
|------|--------|
| AirPlay-Instanz `<REDACTED_NAME>` | nicht ermittelt |
| RAOP-Instanz `<REDACTED_NAME>` | nicht ermittelt |
| AirPlay-Port / TXT für <REDACTED_NAME> | nicht ermittelt |
| RAOP-Port / TXT für <REDACTED_NAME> | nicht ermittelt |
| TXT für `_sleep-proxy` <REDACTED_NAME> | nicht ermittelt |
| TXT für `_remoted` / `ncm` | nicht ermittelt |
| Vollständige binärfreie Darstellung aller meshcop/trel-TXT-Bytes | nicht ermittelt |
| `dns-sd -L`-Antwort explizit auf IF 21 (en11) für companion/hap/etc. | nicht ermittelt (Lookup meldete IF 11) |
| Ob Meta-Browse `_airplay`/`_raop` auf IF 21/22 von <REDACTED_NAME> oder anderem Host stammt | nicht ermittelt |

---

## 8. Ausgeführte Befehle

```bash
dns-sd -B _services._dns-sd._udp local.          # max. 15 s
dns-sd -G v4v6 <DEVICE_NAME>.local                     # max. 15 s
dns-sd -B _airplay._tcp local.                   # max. 15 s
dns-sd -B _raop._tcp local.                      # max. 15 s
dns-sd -B _companion-link._tcp local.            # max. 15 s
dns-sd -B _hap._tcp local.                       # max. 15 s
dns-sd -B _sleep-proxy._udp local.               # max. 15 s
dns-sd -B _remoted._tcp local.                   # max. 15 s
dns-sd -B _trel._udp local.                      # max. 15 s
dns-sd -B _meshcop._udp local.                   # max. 15 s
dns-sd -B _srpl-tls._tcp local.                  # max. 15 s
dns-sd -L <REDACTED_NAME> _airplay._tcp local.           # max. 15 s
dns-sd -L <REDACTED_NAME> _raop._tcp local.              # max. 15 s
dns-sd -L <REDACTED_NAME> _companion-link._tcp local.    # max. 15 s
dns-sd -L "HomePodSensor 138543" _hap._tcp local.
dns-sd -L "70-35-60-63.1 <REDACTED_NAME>" _sleep-proxy._udp local.
dns-sd -L ncm _remoted._tcp local.
dns-sd -L <REDACTED_NAME> _meshcop._udp local.
dns-sd -L <REDACTED_NAME> _srpl-tls._tcp local.
dns-sd -L d6bf49526df9f15d _trel._udp local.
scutil --dns
arp -n <PRIVATE_IP>
route -n get <PRIVATE_IP>
```

---

## 9. Logs

Geschwärzte Kopien unter `logs/redacted/` (Zeitstempel `20260710_132639`). MAC-Adressen und IPv6-Link-Local/ULA in den geschwärzten Logs ersetzt. Rohdaten unter `logs/raw/`.
