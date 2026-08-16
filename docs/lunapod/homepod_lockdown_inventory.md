# Lockdown / CoreDevice Inventory — untrusted-Pfad (lesend)

**Datum:** 2026-07-10  
**Projekt:** LunaPod_Export  
**Zeitstempel der Logs:** `20260710_135247`  
**Gerät (RSD):** `ncm-1` (`ncm-device`), Interface `en12`  
**ProductType:** `AudioAccessory5,1` · **HWModel:** `B520AP` · **HardwarePlatform:** `t8006`  
**Methode:** Hilfe/Unterbefehle lokal; Geräte-/Service-Listen und Properties nur lesend; keine Service-Session zu einem einzelnen Dienst; kein Pairing ändern; kein netcat/relay/setup-ssh

---

## 1. Belegt am Gerät (RSD / CoreDevice-Listen)

### 1.1 Pairing-Status

| Quelle | Befehl | Ergebnis |
|--------|--------|----------|
| CoreDevice | `devicectl list devices` | `<REDACTED_NAME>` / `<REDACTED_NAME>.coredevice.local` — State `available (paired)`, Model `AudioAccessory5,1`, Identifier `<UUID>` |
| RSD | `remotectl show` / `dumpstate` | kein separates Pairing-Feld; `DeviceSupportsLockdown => true`, `SensitivePropertiesVisible => true` |

Lockdown-`Pair` / `ValidatePair` / `AMDeviceIsPaired` am Gerät: **nicht ausgeführt** → Lockdown-Pairing-Status jenseits der CoreDevice-Zeile: **nicht ermittelt**.

### 1.2 Sichtbare Service-Namen (`ncm-1`)

| Service | ServiceVersion | UsesRemoteXPC |
|---------|----------------|---------------|
| `com.apple.mobile.lockdown.remote.untrusted` | `1` | `false` |
| `com.apple.internal.dt.coredevice.untrusted.tunnelservice` | `2` | `true` |
| `com.apple.mobile.insecure_notification_proxy.remote` | `1` | `true` |
| `com.apple.mobile.insecure_notification_proxy.shim.remote` | — | `false` |
| `com.apple.osanalytics.logTransfer` | — | `true` |

**Local Services** (unter `ncm-1`):

- `com.apple.osanalytics.logTransfer`
- `com.apple.osanalytics.logRelay`

### 1.3 Protokollversionen / RemoteXPC (Gerät)

| Feld | Wert |
|------|------|
| Messaging Protocol Version | `7` |
| Encrypted RemoteXPC | `disabled` |
| RemoteXPCVersionFlags | `72057594037927942` |
| Host CoreDevice (`devicectl --version`) | `477.39` |

### 1.4 Tunnel-Metadaten (lesend)

| Quelle | Inhalt |
|--------|--------|
| `dumpstate` / `show` | Service `com.apple.internal.dt.coredevice.untrusted.tunnelservice` vorhanden (Version 2, UsesRemoteXPC true) |
| `dump-local-ports` | nur `logTransfer` Port `54059`, `logRelay` Port `54060` auf `en12` |

Weitere Tunnel-Endpunkte, Tunnel-IPs, Tunnel-Ports oder Session-Metadaten: **nicht ermittelt** (keine Session zum tunnelservice geöffnet).

### 1.5 RSD-Property-Namen und Werte (`show` / `get-property`)

| Property | Wert |
|----------|------|
| AppleInternal | `false` |
| CPUArchitecture | `arm64e` |
| ChipID | `32774` |
| EffectiveProductionStatusSEP | `true` |
| EthernetMacAddress | `[REDACTED-MAC]` |
| HWModel | `B520AP` |
| HasSEP | `true` |
| HumanReadableProductVersionString | `26.5` |
| ThinningProductType | `AudioAccessory5,1` |
| LocationID | `17825792` |
| IsUIBuild | `true` |
| RegionInfo | `D/A` |
| HWModelDescriptionForUserVisibility | `B520AP` |
| RestoreLongVersion | `23.12.471.0.0,0` |
| DeviceSupportsLockdown | `true` |
| EffectiveSecurityModeAp | `true` |
| SigningFuse | `true` |
| SupplementalBuildVersion | `23L471` |
| InterfaceName | `en12` |
| BuildVersion | `23L471` |
| OSVersion | `26.5` |
| SensitivePropertiesVisible | `true` |
| Image4CryptoHashMethod | `sha2-384` |
| MobileDeviceMinimumVersion | `1827.100.14` |
| ProductName | `Apple TVOS` |
| ProductType | `AudioAccessory5,1` |
| SerialNumber | `[REDACTED-SERIAL]` |
| BootSessionUUID | `<UUID>` |
| BoardId | `34` |
| DeviceColor | `1` |
| EffectiveProductionStatusAp | `true` |
| EffectiveSecurityModeSEP | `true` |
| StoreDemoMode | `false` |
| UniqueChipID | `[REDACTED-ECID]` |
| UniqueDeviceID | `[REDACTED-UDID]` |
| ProductTypeDescForUserVisibility | `AudioAccessory5,1` |
| OSInstallEnvironment | `false` |
| RemoteXPCVersionFlags | `72057594037927942` |
| CertificateProductionStatus | `true` |
| CertificateSecurityMode | `true` |
| DeviceClass | `AudioAccessory` |
| DeviceEnclosureColor | `1` |
| ModelNumber | `MY5G2` |
| RegionCode | `D` |
| SecurityDomain | `1` |
| InterfaceIndex | `22` |
| HardwarePlatform | `t8006` |
| Image4Supported | `true` |
| IsVirtualDevice | `false` |

`get-property` bestätigt: `DeviceSupportsLockdown=true`, `SensitivePropertiesVisible=true`.

### 1.6 Lockdown-Domain-Namen am Gerät

Über den sichtbaren untrusted-Lockdown-Service wurden **keine** Domains abgefragt (kein `GetValue` / keine Service-Session).

**Erkannte Lockdown-Domain-Namen am Gerät:** **nicht ermittelt**.

---

## 2. Lokal in Host-Binaries gefunden (nicht am Gerät abgefragt)

### 2.1 Service-/Pfad-Strings

| String | Fundort (strings) |
|--------|-------------------|
| `com.apple.mobile.lockdown.remote.untrusted` | `MobileDevice.framework` |
| `com.apple.mobile.lockdown.remote.trusted` | `MobileDevice.framework` |
| `com.apple.mobile.lockdown` | `MobileDevice.framework` |
| `com.apple.mobile.lockdown.request_pair` | `MobileDevice.framework` |
| `com.apple.mobile.lockdown.request_host_buid` | `MobileDevice.framework` |
| `com.apple.internal.dt.coredevice.untrusted.tunnelservice` | `RemotePairingDevice.framework` |
| `DeviceSupportsLockdown` | `remoted`, `RemotePairingDevice`, `CoreDevice` |
| `SensitivePropertiesVisible` | `remoted` |
| `RemoteXPC` / TLS-Hinweise | `remoted`, `remotectl` (`Encrypted RemoteXPC: %s`), `CoreDevice` |

### 2.2 Lockdown-Protokoll-Operationsstrings (`MobileDevice`)

Exakte Strings gefunden:

- `QueryType`
- `GetValue`
- `SetValue`
- `RemoveValue`
- `StartService`
- `StartSession`
- `StopSession`
- `Pair`
- `Unpair`

Exakte Strings **nicht** gefunden in den durchsuchten Pfaden (`PrivateFrameworks`, `Developer/PrivateFrameworks`, `usr/libexec`):

- `EnableSessionSSL`
- `ValidatePair`

Zugehörige **Symbole** in `MobileDevice` (nm): `_AMDeviceValidatePairing`, `_AMDeviceStartService`, `_AMDeviceSecureStartService`, `_AMDeviceStartSession`, `_AMDeviceStopSession`, `_AMDevicePair`, `_AMDeviceUnpair`, `_AMDeviceCopyValue`, `_AMDeviceIsPaired`. Symbol `_AMDeviceEnableSessionSSL` / String `EnableSessionSSL`: **nicht gefunden**.

### 2.3 Host-Strings, die wie Lockdown-Domains/Keys aussehen

Aus `MobileDevice` / `AMPDevicesAgent` (nur Host-Strings; Verfügbarkeit auf dem HomePod über untrusted: **nicht ermittelt**):

| Kategorie | Namen |
|-----------|-------|
| Domain-/Bundle-ähnlich | `com.apple.disk_usage`, `com.apple.iTunes`, `com.apple.developer`, `com.apple.mobile.wireless_lockdown`, `com.apple.mobile.internal` (AMPDevicesAgent), `com.apple.mobile.battery` (AMPDevicesAgent), `com.apple.fairplay` (AMPDevicesAgent), `com.apple.Accessibility` (AMPDevicesAgent) |
| Service-ähnlich (Host) | `com.apple.mobile.installation_proxy`, `com.apple.mobile.notification_proxy`, `com.apple.mobile.insecure_notification_proxy`, `com.apple.mobile.house_arrest`, `com.apple.mobile.file_relay`, `com.apple.mobile.heartbeat`, `com.apple.mobile.assertion_agent`, `com.apple.mobile.mobile_image_mounter`, `com.apple.mobile.restored`, `com.apple.mobile.ramrod`, `com.apple.mobile.ldwatch`, `com.apple.mobile.storage_mounter_proxy.bridge` |
| Protokoll-Keys (MobileDevice) | `Request`, `Error`, `ProtocolVersion`, `Service`, `SessionID`, `HostID`, `SystemBUID`, `EscrowBag`, `DevicePublicKey`, `WiFiMACAddress` |
| Property-ähnlich (MobileDevice) | `ProductType`, `ProductVersion`, `BuildVersion`, `DeviceClass`, `DeviceName`, `HardwareModel`, `SerialNumber`, `UniqueDeviceID`, `UniqueChipID`, `ProtocolVersion`, `BoardId`, `ChipID`, `WiFiAddress`, `IMEI`, `MEID`, `ICCID`, `PasswordProtected`, `ProductionSOC`, `MarketingName`, `OSVersion`, `ReleaseType`, `DeviceEnclosureColor` |

---

## 3. Hilfe und Unterbefehle

### 3.1 `/usr/libexec/remotectl`

Usage (stderr, Exit 64):

| Unterbefehl | Usage-Argumente |
|-------------|-----------------|
| `list` | — |
| `show` | `[-t type] (name\|uuid\|trait)` |
| `get-property` | `[-t type] (name\|uuid\|trait) [service] property` |
| `dumpstate` | — |
| `dump-local-ports` | — |
| `browse` | `[-d (type\|name\|uuid)] [-t timeout]` |
| `echo` | `[-v service_version] [-d …]` |
| `echo-file` | `(…) path` |
| `eos-echo` | — |
| `netcat` | `(…) service` |
| `relay` | `[-b address] [-p port] [-s] (…) service` |
| `convert-bridge-version` | `plist-in-path bin-out-path` |
| `heartbeat` | `(…)` |
| `trampoline` | `[-2 fd] service_name command args …` |
| `reset` | `(…)` |
| `alias` | `(…) alias` |
| `synctime` | `(…)` |
| `identity` | `(show\|create\|delete)` |

### 3.2 `/usr/bin/devicectl`

Top-Level: `device`, `diagnose`, `list`, `manage` · Version `477.39`

| Bereich | Unterbefehle (Hilfe) |
|---------|----------------------|
| `list` | `devices`, `preferredDDI` |
| `manage` | `ddis`, `loggingProfile`, `pair`, `unpair` |
| `device` | `copy`, `info`, `install`, `notification`, `orientation`, `process`, `reboot`, `sysdiagnose`, `uninstall` |
| `device info` | `appIcon`, `apps`, `authListing`, `ddiServices`, `details`, `displays`, `files`, `lockState`, `processes` |

Hilfe zu `device info details`: „This may involve connecting to the device and accessing DDI services.“

---

## 4. Lesend vs. Service-Session / ändernd

### 4.1 Rein lesend (in diesem Lauf ausgeführt)

| Befehl | Einordnung |
|--------|------------|
| `remotectl` / `help` | Hilfe |
| `remotectl list` | Geräte auflisten |
| `remotectl show ncm-1` | Geräte-/Service-/Property-Metadaten |
| `remotectl dumpstate` | lokaler RSD-Zustand |
| `remotectl dump-local-ports` | lokale Port-Metadaten |
| `remotectl get-property ncm-1 DeviceSupportsLockdown` | einzelne Property |
| `remotectl get-property ncm-1 SensitivePropertiesVisible` | einzelne Property |
| `devicectl help` (+ Unterhilfe) | Hilfe |
| `devicectl --version` | Version |
| `devicectl list devices` | Geräte auflisten |
| `devicectl list preferredDDI` | Host-DDI-Metadaten |
| `strings` / `nm` auf Host-Binaries | lokale Analyse |

### 4.2 Würden eine aktive Service-Session starten (nicht ausgeführt)

Laut Usage / Hilfe-Wortlaut:

| Befehl | Grund |
|--------|-------|
| `remotectl netcat … service` | öffnet Verbindung zu genanntem Service |
| `remotectl relay … service` | Relay zu genanntem Service |
| `remotectl echo` / `echo-file` / `eos-echo` | Echo gegen Remote-Pfad |
| `remotectl trampoline … service_name …` | startet Befehl über Service |
| `remotectl heartbeat` | Heartbeat zum Gerät |
| Host-API `StartService` / `AMDeviceStartService` / `AMDeviceSecureStartService` | startet benannten Lockdown-Service |

### 4.3 Ändern Pairing / Zustand (nicht ausgeführt)

| Befehl | Hilfe-Wortlaut |
|--------|----------------|
| `devicectl manage pair` | „Pair with a given device“ |
| `devicectl manage unpair` | „Unpair a manually paired device“ |
| `remotectl reset` | Reset (Usage) |
| `remotectl identity create\|delete` | Identity ändern |
| `remotectl synctime` | Zeit setzen |
| Host-API `Pair` / `Unpair` / `AMDevicePair*` | Pairing ändern |

### 4.4 Möglicherweise Geräte-/DDI-Verbindung (nicht ausgeführt)

Hilfe nennt Verbindung bzw. DDI; nicht ausgeführt, um keine Service-Session zu riskieren:

- `devicectl device info details`
- `devicectl device info ddiServices` (Default `--auto-mount-ddis`)
- `devicectl device info` Unterbefehle: `apps`, `files`, `processes`, `authListing`, `lockState`, `displays`, `appIcon`
- weitere `devicectl device …` (copy/install/notification/process/reboot/sysdiagnose/…)

---

## 5. Nicht ermittelt

| Thema | Status |
|-------|--------|
| Lockdown-Domain-Namen **am Gerät** über untrusted | nicht abgefragt |
| Lockdown-`GetValue`-Property-Werte über untrusted-Service | nicht abgefragt |
| Ob `EnableSessionSSL` als Protokollstring existiert | in durchsuchten Host-Pfaden nicht gefunden |
| Ob `ValidatePair` als Protokollstring existiert | als exakter String nicht gefunden; Symbol `_AMDeviceValidatePairing` vorhanden |
| Tunnel-Session-/Endpoint-Details | nur Service-Name/Version sichtbar |
| Inhalt hinter `com.apple.mobile.lockdown.remote.untrusted` jenseits der Service-Zeile | keine Session |
| Gleichheit CoreDevice-`paired` ↔ Lockdown-Paired | nicht geprüft |

---

## 6. Ausgeführte Befehle (Auszug)

```bash
/usr/libexec/remotectl help
/usr/libexec/remotectl list
/usr/libexec/remotectl show ncm-1
/usr/libexec/remotectl dumpstate
/usr/libexec/remotectl dump-local-ports
/usr/libexec/remotectl get-property ncm-1 DeviceSupportsLockdown
/usr/libexec/remotectl get-property ncm-1 SensitivePropertiesVisible
/usr/bin/devicectl help
/usr/bin/devicectl help list
/usr/bin/devicectl help list devices
/usr/bin/devicectl help manage
/usr/bin/devicectl help manage pair
/usr/bin/devicectl help manage unpair
/usr/bin/devicectl help device
/usr/bin/devicectl help device info
/usr/bin/devicectl help device info details
/usr/bin/devicectl help device info ddiServices
/usr/bin/devicectl --version
/usr/bin/devicectl list devices
/usr/bin/devicectl list preferredDDI
# plus strings/nm auf Host-Frameworks/libexec (lokal)
```

---

## 7. Logs / Schwärzung

- Roh: `logs/raw/` (`20260710_135247_*`, ungeschwärzt)
- Export: `logs/redacted/` und ZIP `exports/homepod_lockdown_inventory.zip`

Geschwärzt: SerialNumber, UniqueChipID/ECID, UniqueDeviceID/UDID, EthernetMacAddress, Public-Key-Fingerprint.  
Nicht geschwärzt: ProductType, HWModel, OS/Build, RSD-/CoreDevice-UUIDs, Interface, Ports, Service-Namen, Protokollversionen, LocationID, ChipID, BoardId, technische Statusfelder.
