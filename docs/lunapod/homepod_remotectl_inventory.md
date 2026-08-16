# remotectl Inventory — lokale Bedienoberfläche und RSD-Zustand

**Datum:** 2026-07-10 13:43:23–13:43:25 (UTC+2)  
**Projekt:** LunaPod_Export  
**Binary:** `/usr/libexec/remotectl`  
**Zeitstempel der Logs:** `20260710_134239`  
**Methode:** nur die unten gelisteten Befehle; Timeout 20 s; keine Remote-Verbindung zu Diensten aufgebaut

---

## 1. Befehlsmatrix

| Befehl | Exit-Code | Timeout | stdout | stderr |
|--------|-----------|---------|--------|--------|
| `/usr/libexec/remotectl` | 64 | nein | leer | Usage + Device Types |
| `/usr/libexec/remotectl help` | 64 | nein | leer | identisch zur Usage |
| `/usr/libexec/remotectl --help` | 64 | nein | leer | identisch zur Usage |
| `/usr/libexec/remotectl list` | 0 | nein | 1 Gerätezeile | leer |
| `/usr/libexec/remotectl show` | 64 | nein | leer | Usage (Argument fehlt) |
| `/usr/libexec/remotectl dumpstate` | 0 | nein | Local device + `ncm-1` | leer |
| `/usr/libexec/remotectl dump-local-ports` | 0 | nein | JSON mit `ncm-1` / en12 | leer |

---

## 2. Vollständige Usage-Ausgabe

Erfasst auf stderr von `remotectl` / `help` / `--help` / `show` (ohne Argumente), Exit 64:

```
usage: remotectl list
usage: remotectl show [-t type] (name|uuid|trait)
usage: remotectl get-property [-t type] (name|uuid|trait) [service] property
usage: remotectl dumpstate
usage: remotectl dump-local-ports
usage: remotectl browse [-d (type|name|uuid)] [-t timeout]
usage: remotectl echo [-v service_version] [-d (type|name|uuid|trait)]
usage: remotectl echo-file (type|name|uuid|trait) path
usage: remotectl eos-echo
usage: remotectl netcat (type|name|uuid|trait) service
usage: remotectl relay [-b address] [-p port] [-s] (type|name|uuid|trait) service
usage: remotectl convert-bridge-version plist-in-path bin-out-path
usage: remotectl heartbeat (type|name|uuid|trait)
usage: remotectl trampoline [-2 fd] service_name command args ... [ -- [-2 fd] service_name command args ... ]
usage: remotectl reset (type|name|uuid|trait)
usage: remotectl alias (type|name|uuid|trait) alias
usage: remotectl synctime (type|name|uuid|trait)
usage: remotectl identity (show|create|delete)

Device Types:

loopback, eos, bridge, host, bridge-external, host-external, 
bonjour-peer, ncm-device, ncm-host, coredevice-device, display-device, display-host, 
coredevice-host, network-peer, compute-controller, compute-node, virtualmachine, virtualmachine-host
```

---

## 3. Verfügbare Unterbefehle (aus Usage)

| Unterbefehl | Argumente laut Usage |
|-------------|----------------------|
| `list` | keine |
| `show` | `[-t type] (name\|uuid\|trait)` |
| `get-property` | `[-t type] (name\|uuid\|trait) [service] property` |
| `dumpstate` | keine |
| `dump-local-ports` | keine |
| `browse` | `[-d (type\|name\|uuid)] [-t timeout]` |
| `echo` | `[-v service_version] [-d (type\|name\|uuid\|trait)]` |
| `echo-file` | `(type\|name\|uuid\|trait) path` |
| `eos-echo` | keine in Usage |
| `netcat` | `(type\|name\|uuid\|trait) service` |
| `relay` | `[-b address] [-p port] [-s] (type\|name\|uuid\|trait) service` |
| `convert-bridge-version` | `plist-in-path bin-out-path` |
| `heartbeat` | `(type\|name\|uuid\|trait)` |
| `trampoline` | `[-2 fd] service_name command args ...` |
| `reset` | `(type\|name\|uuid\|trait)` |
| `alias` | `(type\|name\|uuid\|trait) alias` |
| `synctime` | `(type\|name\|uuid\|trait)` |
| `identity` | `(show\|create\|delete)` |

Device Types laut Usage:  
`loopback`, `eos`, `bridge`, `host`, `bridge-external`, `host-external`, `bonjour-peer`, `ncm-device`, `ncm-host`, `coredevice-device`, `display-device`, `display-host`, `coredevice-host`, `network-peer`, `compute-controller`, `compute-node`, `virtualmachine`, `virtualmachine-host`

---

## 4. Erkannte Geräte (`list` / `dumpstate`)

### 4.1 `remotectl list` (Exit 0)

| Feld | Wert |
|------|------|
| UUID | `<UUID>` |
| Name | `ncm-1` |
| Product Type | `AudioAccessory5,1` |
| HWModel | `B520AP` |
| OS | `26.5 (23L471/-)` |
| Letzte Spalte | `-` |

### 4.2 `remotectl dumpstate` — Remote-Gerät `ncm-1`

| Feld | Wert |
|------|------|
| Anzeigename | `ncm-1` |
| Typ | `ncm-device` |
| State | `connected (connectable)` |
| UUID | `<UUID>` |
| Product Type | `AudioAccessory5,1` |
| DeviceClass | `AudioAccessory` |
| HWModel | `B520AP` |
| OS Build | `26.5 (23L471)` |
| ProductName | `Apple TVOS` |
| InterfaceName | `en12` |
| InterfaceIndex | `22` |
| LocationID | `17825792` |
| Messaging Protocol Version | `7` |
| Encrypted RemoteXPC | `disabled` |
| Heartbeat | `0 heartbeats sent, 0 received` |
| BootSessionUUID | `<UUID>` |
| Serial / ECID / UDID / MAC | geschwärzt |

### 4.3 `remotectl dumpstate` — Local device

| Feld | Wert |
|------|------|
| UUID | `<UUID>` |
| Product Type | `Mac16,12` |
| HWModel | `J713AP` |
| OS | `26.2 (25C56)` |
| DeviceClass | `Mac` |
| Messaging Protocol Version | `7` |
| BootSessionUUID | `<UUID>` |
| Serial / ECID / UDID | geschwärzt |
| Public key SHA256 | geschwärzt |

---

## 5. Erkannte Services

### 5.1 Services auf `ncm-1` (`dumpstate`)

| Service | Version / Properties |
|---------|----------------------|
| `com.apple.mobile.insecure_notification_proxy.remote` | Version 1; `UsesRemoteXPC => true` |
| `com.apple.mobile.lockdown.remote.untrusted` | Version 1; `UsesRemoteXPC => false` |
| `com.apple.osanalytics.logTransfer` | `UsesRemoteXPC => true` |
| `com.apple.internal.dt.coredevice.untrusted.tunnelservice` | Version 2; `UsesRemoteXPC => true` |
| `com.apple.mobile.insecure_notification_proxy.shim.remote` | `UsesRemoteXPC => false` |

Local Services (unter `ncm-1`):

- `com.apple.osanalytics.logTransfer`
- `com.apple.osanalytics.logRelay`

### 5.2 Services auf Local device (`dumpstate`)

- `com.apple.dt.remoteFetchSymbols`
- `com.apple.AppleQEMUGuestAgent`
- `com.apple.mobile.storage_mounter_proxy.bridge.macOS`
- `com.apple.mobile.notification_proxy.remote`
- `com.apple.security.cryptexd.remote`
- `com.apple.testmanagerd.remote.automation`
- `com.apple.mobile.storage_mounter_proxy.bridge`
- `com.apple.CSCSupportd`
- `com.apple.sysdiagnose.remote.trusted`
- `com.apple.osanalytics.logTransfer`
- `com.apple.osanalytics.logRelay`
- `com.apple.sysdiagnose.remote`
- `com.apple.corecaptured.remoteservice`
- `com.apple.modelmanager.remote`
- `com.apple.remote.installcoordination_proxy`
- `ssh`

---

## 6. Lokale Ports (`dump-local-ports`)

| Gerät | Interface | Service | Port |
|-------|-----------|---------|------|
| `ncm-1` | `en12` | `com.apple.osanalytics.logTransfer` | `54059` |
| `ncm-1` | `en12` | `com.apple.osanalytics.logRelay` | `54060` |
| `ncm-1` | `en12` | udid | `[REDACTED-UDID]` |

---

## 7. Lesend vs. verbindend / ändernd

### 7.1 In diesem Lauf ausgeführt — Erscheinungsbild

| Befehl | Beobachtung | Einordnung in diesem Lauf |
|--------|-------------|---------------------------|
| `remotectl` / `help` / `--help` | nur Usage auf stderr | rein lesend (Hilfe) |
| `list` | Gerätezeile, Exit 0 | rein lesend (lokaler RSD-Zustand) |
| `show` (ohne Argument) | Usage, Exit 64 | Hilfe / fehlendes Argument; kein Gerätezugriff belegt |
| `dumpstate` | Local + `ncm-1`-Zustand, Exit 0 | rein lesend (lokaler RSD-Zustand) |
| `dump-local-ports` | JSON, Exit 0 | rein lesend (lokaler RSD-Zustand) |

### 7.2 Nicht ausgeführt — laut Usage-Text verbindend oder ändernd

| Befehl | Grund der Einordnung (nur Usage-Wortlaut) |
|--------|-------------------------------------------|
| `netcat … service` | Service-Zugriff laut Usage |
| `relay … service` | Relay zu Service laut Usage |
| `echo` / `echo-file` / `eos-echo` / `heartbeat` | Zielgerät `(type\|name\|uuid\|trait)` laut Usage |
| `trampoline … command` | startet `command` laut Usage |
| `reset` | Reset-Ziel laut Usage |
| `identity create\|delete` | create/delete laut Usage |
| `alias` | setzt Alias laut Usage |
| `synctime` | Zielgerät laut Usage |
| `convert-bridge-version` | schreibt `bin-out-path` laut Usage |

### 7.3 Nicht ausgeführt — Einordnung aus Usage allein unklar

| Befehl | Hinweis |
|--------|---------|
| `show` mit Argument | nicht ausgeführt; Wirkung nicht belegt |
| `get-property` | nicht ausgeführt; Wirkung nicht belegt |
| `browse` | nicht ausgeführt; Wirkung nicht belegt |
| `identity show` | nicht ausgeführt; Wirkung nicht belegt |

---

## 8. Nicht ermittelt

| Wert | Status |
|------|--------|
| Ausgabe von `show` mit Geräteargument | nicht ermittelt (nicht ausgeführt) |
| Bonjour-/network-/setup-ssh-Unterbefehle in der Usage dieses Laufs | nicht enthalten in der erfassten Usage |
| Ob `dumpstate`/`list` intern Netzwerkpakete senden | nicht ermittelt |
| Timeout-Abbruch | trat nicht auf |

---

## 9. Logs / Schwärzungspolitik

Pro Befehl: `.stdout.txt`, `.stderr.txt`, `.meta.txt`  
- Roh: `logs/raw/` (ungeschwärzt)  
- Export-Kopien: `logs/redacted/` (`20260710_134239`)

Geschwärzt ausschließlich:
- Seriennummer
- ECID / UniqueChipID
- UDID / UniqueDeviceID
- MAC-Adresse
- Apple-ID-/Accountdaten (falls vorhanden)
- private Schlüssel / Tokens / Public-Key-Fingerprints

Nicht geschwärzt:
- Product Type, HWModel, OS-Version/Build
- RSD-UUIDs / BootSessionUUID
- Interface-Namen und -Indizes, Ports, Service-Namen
- Protokollversionen, LocationID, technische Statusfelder
