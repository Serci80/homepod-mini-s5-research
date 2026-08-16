# Lokale Analyse — `_remoted._tcp` / NCM / en12

**Datum:** 2026-07-10 13:37:29 (UTC+2)  
**Projekt:** LunaPod_Export  
**Methode:** nur lokale, lesende Analyse  
**Zeitstempel der Logs:** `20260710_133729`

Bekannter Endpunkt (aus früherer Bonjour-Erfassung, hier nicht erneut kontaktiert):  
`ncm._remoted._tcp` → `<REDACTED_NAME>.local.:57549` auf IF 22 / en12.

---

## 1. Laufende Prozesse (Belegt)

| Prozessname | PID | User | Binary-Pfad | Quelle |
|-------------|-----|------|-------------|--------|
| remoted | 115 | root | `/usr/libexec/remoted` | `ps aux`; `launchctl print system/com.apple.remoted` |
| usbmuxd | 141 | _usbmuxd | `/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/Resources/usbmuxd` | `ps aux` |
| AMPDeviceDiscoveryAgent | 497 | <USER> | `/System/Library/PrivateFrameworks/AMPDevices.framework/Versions/A/Support/AMPDeviceDiscoveryAgent` | `ps aux` |

`AMPDevicesAgent` war zum Zeitpunkt der `ps`-Erfassung nicht in der gefilterten Prozessliste.

`mediaremoted`, `avatarsd`, `stickersd` erschienen in der breiten `ps`-Suche durch Namensmuster, sind hier nicht als `_remoted._tcp`-Client belegt.

---

## 2. Launch-Services (Belegt)

### 2.1 `com.apple.remoted`

| Feld | Wert | Quelle |
|------|------|--------|
| Label | `com.apple.remoted` | `/System/Library/LaunchDaemons/com.apple.remoted.plist` |
| Program | `/usr/libexec/remoted` | dieselbe Plist; `plutil -p` |
| KeepAlive | true | `plutil -p` |
| state | running | `launchctl print system/com.apple.remoted` |
| pid | 115 | `launchctl print` |
| Bundle-ID / codesign Identifier | `com.apple.remoted` | `codesign -d -vvv /usr/libexec/remoted` |

MachServices (Plist):

- `com.apple.remoted`
- `com.apple.remoted.control`
- `com.apple.remoted.coredevice`
- `com.apple.remoted.compute-platform`
- `com.apple.remoted.virtualization`
- `com.apple.remoted.watchdog`

PublishesEvents (Plist):

- `com.apple.remoted.service`
- `com.apple.remoted.compute-platform`
- `com.apple.remoteservicediscovery.events`

### 2.2 Weitere Launch-Einträge (Namen belegt)

| Label | Domain | Quelle |
|-------|--------|--------|
| `com.apple.usbmuxd` | system | `launchctl print system` (grep) |
| `com.apple.AMPDeviceDiscoveryAgent` | LaunchAgent | `/System/Library/LaunchAgents/com.apple.AMPDeviceDiscoveryAgent.plist` |
| `com.apple.AMPDevicesAgent` | LaunchAgent | `/System/Library/LaunchAgents/com.apple.AMPDevicesAgent.plist` |
| `com.apple.CoreDevice.remotepairingd` | user | `launchctl print user/$(id -u)` (grep); Zustand in der Ausgabe: nicht als laufend mit PID belegt |
| `com.apple.dt.RemotePairingDataVaultHelper` | system | `launchctl print system` (grep) |
| `com.apple.RemotePairTool` | system | `launchctl print system` (grep) |

---

## 3. Binaries / Client-Werkzeuge (Belegt)

| Name | Pfad | codesign Identifier | Projekt-String | Quelle |
|------|------|---------------------|----------------|--------|
| remoted | `/usr/libexec/remoted` | `com.apple.remoted` | `PROGRAM:remoted  PROJECT:RemoteServiceDiscovery-202.60.3` | `codesign`; `strings` |
| remotectl | `/usr/libexec/remotectl` | `com.apple.remotectl` | `PROGRAM:remotectl  PROJECT:RemoteServiceDiscovery-202.60.3` | `codesign`; `strings` |

### 3.1 `remotectl` — in Strings gefundene usage-Zeilen

Quelle: `strings /usr/libexec/remotectl`

- `remotectl list`
- `remotectl show`
- `remotectl browse`
- `remotectl dumpstate`
- `remotectl dump-local-ports`
- `remotectl bonjour ((enable|enable-loopback interface_name)|(disable))`
- `remotectl network ((enable interface_name)|disable|(connect address)|(disconnect …))`
- `remotectl netcat (type|name|uuid|trait) service`
- `remotectl relay …`
- `remotectl echo` / `echo-file` / `heartbeat` / `get-property` / `identity` / `loopback` / `setup-ssh` / `ssh-tunnel` / `compute` / …

Diese usage-Zeilen sind lokale String-Funde. Es wurde kein `remotectl`-Befehl gegen den HomePod ausgeführt.

---

## 4. Frameworks (Belegt)

| Framework | Pfad / Abhängigkeit | Quelle |
|-----------|---------------------|--------|
| RemoteServiceDiscovery | von `remoted`/`remotectl` gelinkt (`…/RemoteServiceDiscovery.framework`, Version 202.60.3) | `otool -L` |
| RemoteXPC | von `remoted`/`remotectl` gelinkt | `otool -L` |
| BridgeXPC | von `remoted`/`remotectl` gelinkt | `otool -L` |
| Network | von `remoted`/`remotectl` gelinkt | `otool -L` |
| MobileDevice | Framework vorhanden; enthält `usbmuxd` | Verzeichnislisting |
| AMPDevices | Framework vorhanden; enthält AMP-Agents | Verzeichnislisting |
| RemotePairingDevice | Framework vorhanden | Verzeichnislisting |

Hinweis zum Framework-Binary: Unter  
`/System/Library/PrivateFrameworks/RemoteServiceDiscovery.framework/Versions/A/`  
lagen bei der Dateisuche nur `Resources/` und `_CodeSignature/` (kein separates Mach-O im Framework-Verzeichnis). Die Abhängigkeit erscheint dennoch in `otool -L` von `remoted` (dyld shared cache).

`CoreDevice.framework` als Verzeichnis unter `/System/Library/PrivateFrameworks` mit maxdepth-4-Suche: **nicht ermittelt** (0 Treffer). Der String `CoreDevice` und die Klasse `RSDRemoteCoreDeviceDevice` sowie MachService `com.apple.remoted.coredevice` sind in `remoted`-Strings bzw. der remoted-Plist belegt.

---

## 5. Gefundene `_remoted._tcp`- und NCM-Strings in `/usr/libexec/remoted`

Quelle: `strings /usr/libexec/remoted`

### 5.1 Bonjour-Diensttypen

| String | Quelle |
|--------|--------|
| `_remoted._tcp` | `/usr/libexec/remoted` |
| `_remoted_bp._tcp` | `/usr/libexec/remoted` |
| `_remoted_compute._tcp` | `/usr/libexec/remoted` |

### 5.2 NCM-bezogene Klassen / IOKit-Namen

| String | Quelle |
|--------|--------|
| `RSDNCMInterface` | `/usr/libexec/remoted` |
| `RSDRemoteNCMDevice` | `/usr/libexec/remoted` |
| `RSDRemoteNCMHostDevice` | `/usr/libexec/remoted` |
| `RSDRemoteNCMDeviceDevice` | `/usr/libexec/remoted` |
| `AppleUSBNCMData` | `/usr/libexec/remoted` |
| `AppleUSBNCMDataAux` | `/usr/libexec/remoted` |
| `AppleUSBDeviceNCMData` | `/usr/libexec/remoted` |
| `AppleUSBDeviceNCMPrivateEthernetInterface` | `/usr/libexec/remoted` |
| `ncm_host` / `ncm_device` / `ncm_common` | `/usr/libexec/remoted` |
| `Initializing ncm host backend` | `/usr/libexec/remoted` |
| `Initializing ncm device backend` | `/usr/libexec/remoted` |
| `NCM device attached` | `/usr/libexec/remoted` |
| `IOServiceAddInterestNotification on ncm interface` | `/usr/libexec/remoted` |

### 5.3 Interface-Namenshinweis (kein Literal `en12`)

| String | Quelle |
|--------|--------|
| Assertion mit `strncmp(ifname, "en", …)` bzw. `"anpi"` | `/usr/libexec/remoted` |
| `enabling bonjour for interface name:%s index:%d` | `/usr/libexec/remoted` |
| `bonjour-interface-name` | `/usr/libexec/remoted` |

Literaler String `en12`: **nicht ermittelt** in den `remoted`-Strings.

### 5.4 Weitere RSD-/Protokoll-Hinweise (Strings)

| String | Quelle |
|--------|--------|
| `RSDRemoteService` | `/usr/libexec/remoted` |
| `RSDRemoteBonjourPeerDevice` | `/usr/libexec/remoted` |
| `RSDRemoteCoreDeviceDevice` | `/usr/libexec/remoted` |
| `RemoteServiceDiscovery` | `/usr/libexec/remoted` |
| `got incoming remoted bonjour connection` | `/usr/libexec/remoted` |
| `browsing for other bonjour remoted instances` | `/usr/libexec/remoted` |
| Build-Pfad-Fragment `…/RemoteServiceDiscovery_executables/remoted/modules/identity.m` | `/usr/libexec/remoted` |

---

## 6. Bezug zu en12 / NCM (Belegt vs. nicht ermittelt)

| Aussage | Status |
|---------|--------|
| Frühere Bonjour-Erfassung: `ncm._remoted._tcp` auf IF 22 / en12, Port 57549, Host `<REDACTED_NAME>.local.` | belegt (älterer Logsatz; hier nicht neu abgefragt) |
| Lokaler Daemon `remoted` läuft und enthält `_remoted._tcp` sowie NCM-Backend-Strings | belegt |
| `remoted` enthält generische Behandlung von `en*`-Interfaces und `AppleUSBNCMData` | belegt |
| Offene Sockets von `remoted` auf en12 / Port 57549 via `lsof` | nicht ermittelt (keine Netz-Zeilen in der erfassten `lsof`-Ausgabe) |
| Literal `en12` in lokalen Binaries | nicht ermittelt |

---

## 7. AMPDevices / MobileDevice / usbmuxd (Belegt)

| Komponente | Binary / Label | Quelle |
|------------|----------------|--------|
| usbmuxd | Binary unter MobileDevice; Launch-Label `com.apple.usbmuxd` | `ps`; `launchctl`; Resources-Listing |
| AMPDeviceDiscoveryAgent | LaunchAgent `com.apple.AMPDeviceDiscoveryAgent` | Plist; `ps` |
| AMPDevicesAgent | LaunchAgent `com.apple.AMPDevicesAgent` | Plist |

In den untersuchten `remoted`-Strings: Treffer auf NCM/IOKit/`_remoted._tcp`.  
Explizite Strings `_remoted._tcp` in AMPDevices-/usbmuxd-Binaries: in dieser Analyse **nicht** als Trefferliste erfasst (nicht ermittelt).

---

## 8. Nicht ermittelt

| Wert | Status |
|------|--------|
| Aktive TCP-Verbindung Mac → `<REDACTED_NAME>.local:57549` | nicht ermittelt (nicht geprüft; keine Verbindung aufgebaut) |
| `lsof`-Nachweis en12 für `remoted` | nicht ermittelt |
| Separates `CoreDevice.framework`-Verzeichnis | nicht ermittelt |
| Laufende PID für `com.apple.CoreDevice.remotepairingd` | nicht ermittelt |
| `_remoted._tcp` in AMPDevices-/usbmuxd-`strings` | nicht ermittelt |
| Literal `en12` in `remoted` | nicht ermittelt |

---

## 9. Ausgeführte lokale Befehle

```bash
ps aux | grep -Ei 'remoted|CoreDevice|MobileDevice|AMPDevices|usbmuxd|…'
launchctl print system | grep -Ei 'remoted|CoreDevice|…'
launchctl print user/$(id -u) | grep -Ei '…'
launchctl print system/com.apple.remoted
find /System/Library/LaunchDaemons /System/Library/LaunchAgents …
find /usr/libexec /System/Library/PrivateFrameworks …
plutil -p /System/Library/LaunchDaemons/com.apple.remoted.plist
plutil -p …/com.apple.AMPDeviceDiscoveryAgent.plist
plutil -p …/com.apple.AMPDevicesAgent.plist
strings /usr/libexec/remoted
strings /usr/libexec/remotectl
codesign -d -vvv /usr/libexec/remoted
codesign -d -vvv /usr/libexec/remotectl
otool -L /usr/libexec/remoted
otool -L /usr/libexec/remotectl
lsof -nP -c remoted   # ohne Netztreffer in der erfassten Ausgabe
```

Keine Netzwerkverbindung, kein Portscan, keine Änderungen.

---

## 10. Logs

Geschwärzte Kopien: `logs/redacted/` mit Zeitstempel `20260710_133729`.  
Rohdaten: `logs/raw/`.
