# remotectl Properties — ncm-1

**Datum:** 2026-07-10 13:49:37 (UTC+2)  
**Projekt:** LunaPod_Export  
**Gerät:** `ncm-1` (`ncm-device`)  
**Zeitstempel der Logs:** `20260710_134937`  
**Methode:** nur `show` / `get-property`; keine Service-Verbindungen, keine Änderungen

---

## 1. Befehlsmatrix

| Befehl | Exit | Timeout | stdout-Bytes |
|--------|------|---------|--------------|
| `remotectl show ncm-1` | 0 | nein | 2174 |
| `remotectl show -t ncm-device ncm-1` | 0 | nein | 2174 |
| `remotectl get-property ncm-1 ProductType` | 0 | nein | 18 |
| `remotectl get-property ncm-1 HardwarePlatform` | 0 | nein | 6 |
| `remotectl get-property ncm-1 ChipID` | 0 | nein | 6 |
| `remotectl get-property ncm-1 BoardId` | 0 | nein | 3 |
| `remotectl get-property ncm-1 DeviceSupportsLockdown` | 0 | nein | 5 |
| `remotectl get-property ncm-1 SensitivePropertiesVisible` | 0 | nein | 5 |
| `remotectl get-property ncm-1 InterfaceName` | 0 | nein | 5 |
| `remotectl get-property ncm-1 BuildVersion` | 0 | nein | 7 |

`show ncm-1` und `show -t ncm-device ncm-1` lieferten identische Ausgaben (bytegleich).

---

## 2. `get-property`-Ergebnisse

| Property | Wert |
|----------|------|
| ProductType | `AudioAccessory5,1` |
| HardwarePlatform | `t8006` |
| ChipID | `32774` |
| BoardId | `34` |
| DeviceSupportsLockdown | `true` |
| SensitivePropertiesVisible | `true` |
| InterfaceName | `en12` |
| BuildVersion | `23L471` |

---

## 3. `show ncm-1` — Übersicht

| Feld | Wert |
|------|------|
| Name | `ncm-1` |
| Typ | `ncm-device` |
| State | `connected (connectable)` |
| UUID | `<UUID>` |
| Product Type | `AudioAccessory5,1` |
| OS Build | `26.5 (23L471)` |
| Messaging Protocol Version | `7` |
| Encrypted RemoteXPC | `disabled` |
| Heartbeat | `0 heartbeats sent, 0 received` |

---

## 4. Vollständige Properties (`show`)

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

---

## 5. Services (`show`)

**Services:**

- `com.apple.mobile.insecure_notification_proxy.remote`
- `com.apple.mobile.lockdown.remote.untrusted`
- `com.apple.osanalytics.logTransfer`
- `com.apple.internal.dt.coredevice.untrusted.tunnelservice`
- `com.apple.mobile.insecure_notification_proxy.shim.remote`

**Local Services:**

- `com.apple.osanalytics.logTransfer`
- `com.apple.osanalytics.logRelay`

---

## 6. Nicht ermittelt

| Wert | Status |
|------|--------|
| Abweichung zwischen `show` und `show -t ncm-device` | keine (identisch) |
| Timeout | trat nicht auf |
| stderr bei allen Befehlen | leer |

---

## 7. Ausgeführte Befehle

```bash
/usr/libexec/remotectl show ncm-1
/usr/libexec/remotectl show -t ncm-device ncm-1
/usr/libexec/remotectl get-property ncm-1 ProductType
/usr/libexec/remotectl get-property ncm-1 HardwarePlatform
/usr/libexec/remotectl get-property ncm-1 ChipID
/usr/libexec/remotectl get-property ncm-1 BoardId
/usr/libexec/remotectl get-property ncm-1 DeviceSupportsLockdown
/usr/libexec/remotectl get-property ncm-1 SensitivePropertiesVisible
/usr/libexec/remotectl get-property ncm-1 InterfaceName
/usr/libexec/remotectl get-property ncm-1 BuildVersion
```

---

## 8. Logs / Schwärzung

- Roh: `logs/raw/` (ungeschwärzt)
- Export-Kopien: `logs/redacted/` (`20260710_134937`)

Geschwärzt: Seriennummer, ECID, UDID, MAC.  
Nicht geschwärzt: Product Type, HWModel, OS/Build, UUIDs, Interface, Ports, Services, LocationID, ChipID, BoardId, technische Statusfelder.
