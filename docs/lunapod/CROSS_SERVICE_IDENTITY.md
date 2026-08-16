# Cross-Service Identity Map (TEST-004)

**Datum:** 2026-07-12  
**Ziel:** `<PRIVATE_IP>` / `<DEVICE_NAME>-2.local` / `AudioAccessory5,1`  
**Modus:** passiv · nur `dns-sd -B/-L/-Z/-G` · keine TCP-Verbindungen zu Dienste-Ports · kein MITM · kein Internetzugriff  
**Fenster:** Pass1 16:33:58–16:34:09 · Pause ~20s · Pass2 16:34:29–16:34:41 (+0200)  
**Export:** `exports/test004_cross_service_identity/`  
**Hinweis:** Zusätzliche Aufforderung, Payloads an den Pod zu senden, wurde **nicht** ausgeführt (Widerspruch zu TEST-004).

## A) Service-Tabelle (nur IP <PRIVATE_IP> · Pass 1 = Pass 2)

| SERVICE | INSTANCE | HOST | IP | PORT | TXT BYTES | TTL |
|---------|----------|------|----|------|-----------|-----|
| `_companion-link._tcp` | <DEVICE_NAME> | <DEVICE_NAME>-2.local | <PRIVATE_IP> | 49153 | 149 | A=4500; SRV/TXT von dns-sd nicht gemeldet |
| `_airplay._tcp` | <DEVICE_NAME> | <DEVICE_NAME>-2.local | <PRIVATE_IP> | 7000 | 438 | A=4500 |
| `_raop._tcp` | E66BF76214D9@<DEVICE_NAME> | <DEVICE_NAME>-2.local | <PRIVATE_IP> | 7000 | 201 | A=4500 |
| `_hap._tcp` | HomePodSensor 138543 | <DEVICE_NAME>-2.local | <PRIVATE_IP> | 49396 | 76 | A=4500 |

**Interface:** 11 / en0 · **SRV priority/weight:** 0 / 0 (alle vier, aus Zone-Dump)

### TXT Rohdaten (Pass 1, unverändert)

**Companion:**  
`rpMac=2 rpHN=46fd14d221e1 rpFl=0x62792 rpHA=5d6d6b7ced41 rpMd=AudioAccessory5,1 rpVr=715.2 rpAD=d5999d40d219 rpHI=bf9740af4829 rpBA=<MAC_ADDRESS>`

**AirPlay:**  
`acl=0 btaddr=<MAC_ADDRESS> deviceid=<MAC_ADDRESS> c=1 fex=AMp/StBrNTwQoS54 features=0x4A7FCA00,0x3C356BD0 flags=0x80404 gid=<UUID>+<UUID> igl=1 gcgl=1 model=AudioAccessory5,1 protovers=1.1 pi=<UUID> psi=<UUID> pk=24d15c8c6ae6a7dcb1e47054041b5fb6d9cd2fdee87ab93fb92dd2b3ba98ac13 srcvers=950.7.1 osvers=26.5 vv=1`

**RAOP:**  
`cn=0,1,2,3 da=true et=0,3,5 ft=0x4A7FCA00,0x3C356BD0 sf=0x80404 md=0,1,2 am=AudioAccessory5,1 pk=24d15c8c6ae6a7dcb1e47054041b5fb6d9cd2fdee87ab93fb92dd2b3ba98ac13 tp=UDP vn=65537 vs=950.7.1 ov=26.5 vv=1`

**HAP:**  
`c#=2 ff=2 id=<MAC_ADDRESS> md=HomePod pv=1.1 s#=7 sf=0 ci=10 sh=apeO7Q==`

## B) Identity-Matrix

| FELD | COMPANION | AIRPLAY | RAOP | HAP | BEZIEHUNG | STABILITÄT |
|------|-----------|---------|------|-----|-----------|------------|
| deviceid | — | <MAC_ADDRESS> | — (Instance-Präfix E66BF76214D9 = deviceid ohne `:`) | — | ähnlich formatiert / abgeleitet RAOP↔AirPlay | stabil im Test; unverändert vs TEST-001 |
| pi | — | <UUID> | — | — | nur in einem Dienst | stabil |
| psi | — | <UUID> | — | — | nur AirPlay | stabil vs TEST-001 |
| gid | — | 1F4306FD-…+4DD3956E-… | — | — | nur AirPlay; kein Teilstring in anderen Services | stabil im Test; =TEST-001; ≠14:58 → sessionspezifisch bekannt |
| btaddr | — | <MAC_ADDRESS> | — | — | nur AirPlay; ≠ deviceid, ≠ rpBA, ≠ RAOP-ID | stabil im Test; geändert vs TEST-001/003 → sessionspezifisch |
| rpBA | <MAC_ADDRESS> | — | — | — | nur Companion; ≠ deviceid/btaddr/hap id/RAOP-ID | stabil im Test; =TEST-003; ≠TEST-001 → sessionspezifisch |
| rpHN | 46fd14d221e1 | — | — | — | nur Companion; kein Teilstring-Treffer | stabil im Test; =TEST-003; sessionspezifisch |
| rpHA | 5d6d6b7ced41 | — | — | — | nur Companion | wie rpHN |
| rpAD | d5999d40d219 | — | — | — | nur Companion | wie rpHN |
| rpHI | bf9740af4829 | — | — | — | nur Companion | wie rpHN |
| pk | — | 24d15c8c…ac13 | 24d15c8c…ac13 (identisch) | — | identisch AirPlay+RAOP | stabil |
| id | — | — | — | <MAC_ADDRESS> | nur HAP; ≠ deviceid/rpBA/btaddr | stabil im Test |
| c# | — | — | — | 2 | nur HAP | stabil |
| ff | — | — | — | 2 | nur HAP | stabil |
| flags | — | 0x80404 | sf=0x80404 (identisch) | — | identisch AirPlay.flags ↔ RAOP.sf | stabil |
| features | — | 0x4A7FCA00,0x3C356BD0 | ft=… (identisch) | — | identisch AirPlay.features ↔ RAOP.ft | stabil |
| model | — | AudioAccessory5,1 | — | — | | stabil |
| rpMd | AudioAccessory5,1 | — | — | — | = AirPlay.model = RAOP.am | stabil |
| am | — | — | AudioAccessory5,1 | — | = model/rpMd | stabil |
| md (HAP) | — | — | — | HomePod | anderes Label (Produktname) | stabil |
| md (RAOP) | — | — | 0,1,2 | — | Protokoll-Flags, kein Modell | stabil |
| srcvers | — | 950.7.1 | vs=950.7.1 | — | identisch AirPlay↔RAOP | stabil |
| osvers | — | 26.5 | ov=26.5 | — | identisch AirPlay↔RAOP | stabil |
| rpVr | 715.2 | — | — | — | nur Companion | stabil (=TEST-001/003) |

**Hostname/IP:** alle vier Dienste → `<DEVICE_NAME>-2.local` / `<PRIVATE_IP>`.  
**B520AP:** in diesen vier TXT-Records **nicht** enthalten (nur früher in mDNS-Ankündigungen als `model=B520AP` gesehen). TXT-Ebene: `AudioAccessory5,1` / HAP `HomePod`.

## C) Pass 1 vs Pass 2

Keine Unterschiede: Keys, Werte, Host, Ports, TXT-Bytes identisch für alle vier Dienste.

## D) Vergleich TEST-001 / TEST-003

### Companion vs TEST-003 (~16:27)
- neue Keys: keine  
- fehlende Keys: keine  
- geänderte Werte: keine  
- unverändert: alle (`rpMac`…`rpBA`)

### Companion vs TEST-001 (~15:58)
- neue/fehlende Keys: keine  
- geändert: `rpHN`, `rpHA`, `rpAD`, `rpHI`, `rpBA`  
- unverändert: `rpMac`, `rpFl`, `rpMd`, `rpVr`

### AirPlay vs TEST-001
- neue/fehlende Keys: keine  
- geändert: `btaddr` (`<MAC_ADDRESS>` → `<MAC_ADDRESS>`)  
- unverändert u.a.: `deviceid`, `pi`, `psi`, `gid`, `pk`, `model`, `features`, `flags`, `srcvers`, `osvers`

### HAP
- Port dynamisch (TEST-001 Known-Check zeitweise closed / anderer Port; hier **49396**)  
- Instance weiterhin `HomePodSensor 138543`

## Spezielle Prüfungen (Roh)

| Frage | Ergebnis |
|-------|----------|
| rpBA = andere MAC/ID? | nein (≠ deviceid, btaddr, HAP id, RAOP-Präfix) |
| rpHN/HA/AD/HI Teil anderer Felder? | keine Treffer |
| gid ganz/teilweise in anderen Services? | nein |
| btaddr = deviceid / rpBA / RAOP-ID? | nein / nein / nein |
| gleicher Hostname alle Dienste? | ja |
| HAP gleicher Host/IP? | ja |
| AudioAccessory5,1 vs B520AP | `AudioAccessory5,1` in Companion/AirPlay/RAOP; HAP `md=HomePod`; `B520AP` nicht in diesen TXT |

## Klassifikation (nur drei Kategorien)

| Kategorie | Felder |
|-----------|--------|
| feste Geräteinformation | `deviceid`, `pi`, `psi`, `pk`, `model`/`rpMd`/`am`, HAP `md=HomePod` |
| Dienst-/Protokollinformation | `srcvers`/`vs`, `osvers`/`ov`, `rpVr`, `features`/`ft`, `flags`/`sf`, `rpMac`, `rpFl`, HAP `c#`/`ff`/`sf`/`s#`/`ci`/`pv`, RAOP `cn`/`et`/`tp`/… |
| wahrscheinlich temporäre Sitzungskennung | `rpHN`, `rpHA`, `rpAD`, `rpHI`, `rpBA`, `btaddr`, `gid` |

## Rohdateien

`raw/pass1/` · `raw/pass2/` · `commands.log` · `meta.txt` · `analysis.json`
