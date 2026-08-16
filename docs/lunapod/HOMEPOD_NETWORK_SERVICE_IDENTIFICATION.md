# HomePod mini — Netzwerk-Dienst-Identifikation

**Datum:** 2026-07-11T23:31–23:33 (Lokal)  
**Gerät:** HomePod mini · `AudioAccessory5,1` · Anzeige **„<DEVICE_NAME>“**  
**UDID (USB-Pairing):** `<REDACTED_DEVICE_ID>`  
**Methode:** passiv — `dns-sd`, `nc`, `curl -I`, `openssl s_client` (ohne Client-Zertifikat), Auswertung vorhandener Host-Logs  
**Keine:** neuen Pairings, Passworttests, Dienststarts, Geräte-Dateiänderungen, Exploits

**Rohdaten:** `exports/network_service_id_20260711/`

---

## 1. Netzwerkübersicht

| Feld | Wert |
|------|------|
| IPv4 (WLAN, en0) | **`<PRIVATE_IP>`** |
| mDNS (aktuell) | **`<DEVICE_NAME>-2.local`** |
| mDNS (AirPlay-Instanz) | `<DEVICE_NAME>-F434F0779F9A.local` → gleiche IPv4 |
| MAC (ARP) | `<MAC_ADDRESS>` |
| USB-NCM (wenn verbunden) | Link-Local **`fe80::508a:3aff:fe9c:e6c4%en12`**, APIPA `<PRIVATE_IP>` |
| Projektname (historisch) | `<REDACTED_NAME>.local` — Bonjour nutzt jetzt **`<DEVICE_NAME>-2`** |

**Hinweis:** Bonjour-Ports sind **dynamisch** (wechseln zwischen Scans). Nur **Well-Known-Ports** (7000, 853) sind stabil; HAP/Sleep-Proxy/TREL nutzen Ephemeral-Ports.

---

## 2. Dienstklassen — Trennung

| Klasse | Bonjour-Typ(e) | Transport | Authentifizierung | Shell? |
|--------|----------------|-----------|-------------------|--------|
| **AirPlay** | `_airplay._tcp` | TCP 7000 | Teilweise offen (`/info` bplist) | **Nein** |
| **RAOP** | `_raop._tcp` | TCP/UDP 7000 | Audio-Stream pairing | **Nein** |
| **HomeKit (HAP)** | `_hap._tcp` | TCP ephemeral | **Ja** (HTTP 470) | **Nein** |
| **Companion-Link** | `_companion-link._tcp` | TCP 49153 | Apple Continuity (paired ecosystem) | **Nein** |
| **Thread / OpenThread** | `_meshcop._udp`, `_srpl-tls._tcp`, `_trel._udp` | UDP/TCP 853 | TLS (853), Mesh Commissioning | **Nein** |
| **Sleep Proxy** | `_sleep-proxy._udp` | UDP ephemeral | mDNS-Steuerung | **Nein** |
| **MobileDevice / Lockdown** | *nicht* per Bonjour auf WLAN | TCP **62078** (siehe §4) | **Ja** (USB-Pairing-BLOB) | **Nein** |
| **RemoteServiceDiscovery** | `_remoted._tcp` (`ncm`) | nur USB-NCM historisch | CoreDevice/RSD | **Nein** |

**`_apple-mobdev2._tcp`** im WLAN: Instanzen mit MAC **`<MAC_ADDRESS>`** / **`<MAC_ADDRESS>`** — **Mac/andere Geräte**, nicht der HomePod (`<MAC_ADDRESS>`). usbmuxd-Logs: `Pariable=false` → ignoriert.

---

## 3. Bonjour TXT-Records (vollständig, Scan 23:31Z)

### 3.1 `_airplay._tcp` — „<DEVICE_NAME>“

**Ziel:** `<DEVICE_NAME>-F434F0779F9A.local:7000`

```
acl=0
btaddr=<MAC_ADDRESS>
deviceid=<MAC_ADDRESS>
c=1
fex=AMp/StBrNTwQoS54
features=0x4A7FCA00,0x3C356BD0
flags=0x80404
gid=<UUID>+<UUID>
igl=1
gcgl=1
model=AudioAccessory5,1
protovers=1.1
pi=<UUID>
psi=<UUID>
pk=79bc7dfc766ea87d0db92fd17d56cc1765aa636a6e21c96b0954a82ff4e90775
srcvers=950.7.1
osvers=26.5
vv=1
```

| Interpretation | Wert |
|----------------|------|
| AirPlay-Protokoll | **1.1** |
| AirTunes/Server-Version | **950.7.1** |
| audioOS | **26.5** |
| Modell | **AudioAccessory5,1** |

### 3.2 `_raop._tcp` — `66721CA2BAB6@<DEVICE_NAME>`

**Ziel:** `:7000` (shared mit AirPlay)

```
cn=0,1,2,3
da=true
et=0,3,5
ft=0x4A7FCA00,0x3C356BD0
sf=0x80404
md=0,1,2
am=AudioAccessory5,1
pk=79bc7dfc766ea87d0db92fd17d56cc1765aa636a6e21c96b0954a82ff4e90775
tp=UDP
vn=65537
vs=950.7.1
ov=26.5
vv=1
```

### 3.3 `_hap._tcp` — `HomePodSensor 138543`

**Ziel:** `<DEVICE_NAME>-2.local:63879` *(Port variiert; früher 57534)*

```
c#=2
ff=2
id=<MAC_ADDRESS>
md=HomePod
pv=1.1
s#=4
sf=0
ci=10
sh=tADr9A==
```

| Key | Bedeutung |
|-----|-----------|
| `md=HomePod` | HomeKit-Gerätetyp |
| `pv=1.1` | HAP-Protokoll 1.1 |
| `c#` / `s#` | Konfigurations-/Status-Counter |
| `sh` | Setup-Hash (Pairing-Referenz) |

### 3.4 `_companion-link._tcp` — „<DEVICE_NAME>“

**Ziel:** `<DEVICE_NAME>-2.local:49153`

```
rpMac=2
rpHN=b3f7b1029eb6
rpFl=0x62792
rpHA=04d15c6143fc
rpMd=AudioAccessory5,1
rpVr=715.2
rpAD=04209c58df51
rpHI=ec2c3c66b554
rpBA=<MAC_ADDRESS>
```

### 3.5 `_sleep-proxy._udp` — `70-35-60-63.1 <DEVICE_NAME>`

**Ziel:** `<DEVICE_NAME>-2.local:65066` *(ephemeral)*  
*(kein TXT außer implizit über Instanzname)*

### 3.6 `_meshcop._udp` — „<DEVICE_NAME>“

**Ziel:** `:49153`

```
rv=1
vn=Apple
mn=BorderRouter
nn=MyHome1425590921
tv=1.3.0
vp=1
dn=DefaultDomain
(+ Binärfelder xp, xa, dd, sb, at, pt, sq, bb)
```

### 3.7 `_srpl-tls._tcp` — „<DEVICE_NAME>“

**Ziel:** `:853`

```
dn=openthread.thread.home.arpa.
pid=b3435d47fce96b1f
did=805def6c4cc86df3
xpanid=c81f49e6f7da438a
priority=64
```

### 3.8 `_trel._udp` — `8e73584b4a1930e6`

**Ziel:** `<DEVICE_NAME>-2.local:50709` *(ephemeral)*

```
xa=<binär>
xp=<binär>
```

---

## 4. Port 62078 — Fokusanalyse

### 4.1 Beobachtung WLAN (`<PRIVATE_IP>:62078`)

| Probe | Ergebnis |
|-------|----------|
| TCP Connect | **Erfolg** |
| HTTP `GET /` | **Connection reset** |
| TLS `s_client` | ClientHello gesendet → **Reset**, **kein** Peer-Zertifikat |
| TLS 1.3 | Handshake **nicht** abgeschlossen |
| nmap | `tcpwrapped` |

**Kein** HTTP-Banner, **kein** TLS-Zertifikat, **kein** SSH/Telnet-String.

### 4.2 Lockdown / MobileDevice?

| Kontext | Port 62078 | Lockdown? |
|---------|------------|-----------|
| **USB via usbmux** | Host-Logs: `connected to [usbmux_N]:62078` | **Ja** — explizit „lockdown port (62078)“ |
| **USB-NCM IPv6** | `connected to [fe80::508a:3aff:fe9c:e6c4%en12]:62078` | **Ja** — AMPDevicesAgent/MobileDevice |
| **WLAN direkt (anonym)** | Reset auf HTTP/TLS | **Nein** — antwortet **nicht** als Lockdown für fremde Probes |

**Quelle USB/Lockdown:** `exports/recovery_trace_20260711_142207/unified_log.txt` (Zeilen u. a. 9200–9203):

```
AMPDevicesAgent: sock connected to [fe80::508a:3aff:fe9c:e6c4%en12]:62078
...
Could not connect to lockdown port (62078) on device ... (wenn getrennt)
```

### 4.3 Einordnung

- **62078 ist der Lockdown-Port** im Apple-MobileDevice-Stack — **aber** erreichbar über **usbmux/NCM** mit **bestehendem USB-Pairing**, Protokoll = **length-prefixed XML plist**, nicht TLS-First.
- Auf **WLAN** lauscht **ebenfalls** TCP 62078, lehnt aber **TLS/HTTP-Probes** ab → vermutlich **derselbe Lockdown-Listener**, der nur korrekte Pairing-Session akzeptiert (kein Banner-Leak).
- **Keine Shell:** Lockdown ist Dienst-Multiplex (`com.apple.mobile.*`), kein Remote-Terminal.

### 4.4 Port 49152 (WLAN)

Gleiches Verhalten wie 62078 bei TLS (Reset, kein Zertifikat). **Nicht** in Bonjour. Vermutlich **interner Apple-Begleitport** (Companion/CoreMedia?) — **unbestimmt**, **kein** öffentliches Protokoll ohne Pairing.

---

## 5. Service → Port Zuordnung (aktueller Scan)

| Dienst | Bonjour-Instanz | Host | Port | Protokoll | Auth |
|--------|-----------------|------|------|-----------|------|
| AirPlay | <DEVICE_NAME> | <DEVICE_NAME>-F434F0779F9A.local | **7000** | HTTP/RTSP, AirTunes/950.7.1 | `/info` offen; Stream pairing |
| RAOP | 66721CA2BAB6@… | (shared) | **7000** | UDP Audio + TCP Control | Pairing für Audio |
| HomeKit HAP | HomePodSensor 138543 | <DEVICE_NAME>-2.local | **63879** *(dyn.)* | HTTP/HAP | **470 Authorization Required** |
| Companion | <DEVICE_NAME> | <DEVICE_NAME>-2.local | **49153** | Binary Continuity | Paired ecosystem |
| Thread SRPL | <DEVICE_NAME> | … | **853** | TLS (Apple dnssd-proxy CN) | TLS, kein anon. HTTP |
| MeshCoP | <DEVICE_NAME> | … | **49153** | UDP | Commissioning |
| TREL | 8e73584b4a1930e6 | … | **50709** *(dyn.)* | UDP | Thread infra |
| Sleep Proxy | 70-35-60-63.1 … | … | **65066** *(dyn.)* | UDP | mDNS |
| **Lockdown (MobileDevice)** | *nicht advertised* | <PRIVATE_IP> / NCM | **62078** | Plist binary | **USB-Pairing erforderlich** |
| Intern? | — | <PRIVATE_IP> | **49152** | unbekannt | Reset ohne Handshake |

**Port 7000** war im Recheck kurz **geschlossen** (AirPlay schläft?) — Bonjour-Eintrag blieb auf `:7000` verweisen.

---

## 6. Authentifizierungsverhalten (passive Probes)

| Endpunkt | Anfrage | Antwort | Auth? |
|----------|---------|---------|-------|
| `:7000/` | HTTP HEAD/GET | `501 Not Implemented` / `404` | Nein (kein Inhalt) |
| `:7000/info` | HTTP GET | **200** + binary plist | **Nein** (Geräte-Metadaten) |
| `:63879/` | HTTP HEAD | **470 Connection Authorization Required** | **Ja** |
| `:853/` | HTTPS HEAD | Timeout / TLS cert (self-signed Apple) | **Ja** (TLS) |
| `:62078` | HTTP/TLS | **RST** | **Ja** (implizit — nur Lockdown-Client) |
| `:49153` | HTTP | Timeout | **Ja** (Companion binary) |

---

## 7. TLS-Zertifikate

| Port | Zertifikat | Anmerkung |
|------|------------|-----------|
| **853** | CN=`com.apple.dnssd-proxy …`, Apple Inc. | SRPL/OpenThread — **erfassbar** mit `-k` |
| **62078** | **Keines** (Reset vor Handshake) | Kein TLS-First |
| **49152** | **Keines** | Wie 62078 |
| **49153** | **Keines** (Timeout) | Nicht HTTP/TLS-first |

---

## 8. MobileDevice vs. WLAN

| Kanal | Pairing | Port | Bonjour | Befund |
|-------|---------|------|---------|--------|
| **USB + usbmux** | **Ja** (bestehend) | 62078 via Mux | — | Lockdown funktionsfähig (Logs) |
| **USB-NCM** | **Ja** | 62078 @ `fe80::…%en12` | `_remoted._tcp` / `ncm` (USB only) | CoreDevice/RSD-Pfad |
| **WLAN** | **Nein** (kein `_apple-mobdev2` für HomePod-MAC) | 62078 offen, aber RST | AirPlay/HAP/Companion/Thread | **Kein** Netzwerk-Lockdown ohne Apple-Stack |

**Fazit:** Bestehende Pairing-Beziehung gilt für **USB/usbmux**, nicht automatisch für **Rohtext-Probes auf WLAN:62078**.

---

## 9. Auffälligkeiten

1. **62078 auf WLAN** akzeptiert TCP, verweigert aber fremde Protokolle — konsistent mit **Lockdown**, nicht mit HTTP-Administration.
2. **Kein `_remoted._tcp`** für HomePod auf WLAN (nur historisch **`ncm`** über USB-NCM IF 22).
3. **Dynamische HAP/Sleep/TREL-Ports** — Portscans müssen Bonjour-Lookup voranstellen.
4. **Zwei mDNS-Namen:** `<DEVICE_NAME>-F434F0779F9A.local` (AirPlay) vs. `<DEVICE_NAME>-2.local` (HAP/Companion) → gleiche IPv4.
5. **Keine Shell-Dienste:** kein SSH (22), kein Telnet, kein offenes HTTPS-Admin-UI.

---

## 10. Interessante Endpunkte für weitere Forschung (read-only)

| Endpunkt | Klasse | Nächster passive Schritt |
|----------|--------|---------------------------|
| `:7000/info` | AirPlay | bplist parsen (Features, MAC, Modell) |
| `:63879` | HAP | Protokoll 470 — nur mit **bestehendem HomeKit-Pairing** |
| `:853` | Thread SRPL | TLS-Fingerprint, cert pinning |
| `:49153` | Companion | Continuity-Frame-Analyse (paired Mac) |
| `usbmux:62078` | Lockdown | vorhandene Tools (`ideviceinfo`, …) **nur USB** |
| NCM `fe80::508a:…:62078` | Lockdown/RSD | `remotectl`/`CoreDevice` **ohne** neues Pairing |

**Nicht empfohlen ohne Freigabe:** Rohe Lockdown-Plists auf WLAN:62078, HomeKit-Pairing-Versuche, Brute-Force.

---

## 11. Kurzfazit

Der HomePod mini exponiert im LAN **Apple-Media-/Smart-Home-Protokolle** (AirPlay, RAOP, HAP, Companion, Thread) — **keine Shell**.

**Port 62078** ist der **MobileDevice-Lockdown-Port** (USB/NCM belegt), auf WLAN **ohne Pairing-Handshake nicht nutzbar** und **kein TLS-Banner-Leak**. Fremde HTTP/TLS-Probes werden mit **RST** beantwortet.

**Keine Geräteänderung** in diesem Lauf.

---

## 12. Artefakte

| Datei | Inhalt |
|-------|--------|
| `exports/network_service_id_20260711/bonjour_txt.txt` | Vollständige TXT-Lookups |
| `exports/network_service_id_20260711/resolve_DEVICE_NAME2.txt` | Host-Auflösung |
| `exports/network_service_id_20260711/ports_recheck.txt` | Port-Status |
| `exports/network_service_id_20260711/hap_auth.txt` | HAP HTTP 470 |
| `exports/network_scan_20260711/` | Vorheriger Breitscan |
| `exports/recovery_trace_20260711_142207/unified_log.txt` | Lockdown :62078 USB/NCM |
