# Lockdown Domains Inventory — HomePod <REDACTED_NAME>

**Datum:** 2026-07-10  
**Projekt:** LunaPod_Export  
**Zeitstempel:** `20260710_141125`  
**Quellcode:** `tools/lockdown_domains_probe.c`  
**Session:** `AMDeviceConnect` 0 → `AMDeviceStartSession` 0 → GetValue → `StopSession` 0 → `Disconnect` 0  
**Pairing:** `AMDeviceIsPaired` = 1  

---

## 1. Lokal bekannte Domains (Host-Strings)

Aus `MobileDevice.framework` / `AMPDevicesAgent` (nicht am Gerät bestätigt, bis abgefragt):

| String | Abgefragt in diesem Lauf |
|--------|--------------------------|
| `com.apple.disk_usage` | ja |
| `com.apple.mobile.battery` | ja |
| `com.apple.mobile.iTunes` | ja |
| `com.apple.international` | ja |
| `com.apple.fairplay` | ja |
| `com.apple.mobile.internal` | ja |
| `com.apple.Accessibility` | nein |
| `com.apple.mobile.restriction` | nein |
| `com.apple.mobile.user_preferences` | nein |
| `com.apple.mobile.backup` | nein |
| `com.apple.mobile.data_sync` | nein |
| `com.apple.mobile.wireless_lockdown` | nein |
| `com.apple.developer` | nein |
| `com.apple.iTunes` (ohne mobile) | nein |

Dokumentierte Abfrage-Auswahl dieses Laufs: die sechs „ja“-Domains plus globale Keys unten.

---

## 2. Session

| Feld | Wert |
|------|------|
| Session aufgebaut | ja |
| Pairing akzeptiert | ja |
| ProductType-Check | `AudioAccessory5,1` OK |
| StartService | nicht aufgerufen |

---

## 3. Globale Keys (Domain = NULL)

| Domain | Key | Status | Typ | Wert | err_code | Quelle |
|--------|-----|--------|-----|------|----------|--------|
| (global) | ProductType | OK | CFString | `AudioAccessory5,1` | 0 | Lockdown GetValue |
| (global) | ProductVersion | OK | CFString | `26.5` | 0 | Lockdown GetValue |
| (global) | BuildVersion | OK | CFString | `23L471` | 0 | Lockdown GetValue |
| (global) | DeviceClass | OK | CFString | `AudioAccessory` | 0 | Lockdown GetValue |
| (global) | HardwareModel | OK | CFString | `B520AP` | 0 | Lockdown GetValue |
| (global) | ProtocolVersion | OK | CFString | `2` | 0 | Lockdown GetValue |
| (global) | DeviceName | OK | CFString | `<REDACTED_NAME>` | 0 | Lockdown GetValue |
| (global) | PasswordProtected | OK | CFBoolean | `false` | 0 | Lockdown GetValue |
| (global) | BoardId | OK | CFNumber | `34` | 0 | Lockdown GetValue |
| (global) | ChipID | OK | CFNumber | `32774` | 0 | Lockdown GetValue |
| (global) | MobileDeviceMinimumVersion | OK | CFString | `1827.100.14` | 0 | Lockdown GetValue |

---

## 4. Domain `com.apple.disk_usage`

`GetValue(domain, NULL)` → CFDictionary count=10.

| Domain | Key | Status | Typ | Wert | err_code |
|--------|-----|--------|-----|------|----------|
| com.apple.disk_usage | (null-key) | OK | CFDictionary | count=10 | 0 |
| com.apple.disk_usage | AmountRestoreAvailable | OK | CFNumber | `29371445248` | 0 |
| com.apple.disk_usage | AmountDataAvailable | OK | CFNumber | `22860468224` | 0 |
| com.apple.disk_usage | TotalDataCapacity | OK | CFNumber | `25434796032` | 0 |
| com.apple.disk_usage | AmountDataReserved | OK | CFNumber | `209715200` | 0 |
| com.apple.disk_usage | TotalDataAvailable | OK | CFNumber | `23796277248` | 0 |
| com.apple.disk_usage | TotalSystemAvailable | OK | CFNumber | `0` | 0 |
| com.apple.disk_usage | CalculateDiskUsage | OK | CFString | `OkilyDokily` | 0 |
| com.apple.disk_usage | TotalDiskCapacity | OK | CFNumber | `32000000000` | 0 |
| com.apple.disk_usage | TotalSystemCapacity | OK | CFNumber | `6301261824` | 0 |
| com.apple.disk_usage | NANDInfo | OK | CFData | length=35216 | 0 |

Zusätzliche Einzel-GetValue (gleiche Domain): `TotalDiskCapacity`, `TotalDataCapacity`, `TotalDataAvailable`, `AmountRestoreAvailable` — jeweils OK, Werte wie oben.

---

## 5. Domain `com.apple.mobile.battery`

`GetValue(domain, NULL)` → CFDictionary count=6.

| Domain | Key | Status | Typ | Wert | err_code |
|--------|-----|--------|-----|------|----------|
| com.apple.mobile.battery | (null-key) | OK | CFDictionary | count=6 | 0 |
| com.apple.mobile.battery | HasBattery | OK | CFBoolean | `false` | 0 |
| com.apple.mobile.battery | BatteryIsCharging | OK | CFBoolean | `false` | 0 |
| com.apple.mobile.battery | ExternalChargeCapable | OK | CFBoolean | `true` | 0 |
| com.apple.mobile.battery | BatteryCurrentCapacity | OK | CFNumber | `100` | 0 |
| com.apple.mobile.battery | GasGaugeCapability | OK | CFBoolean | `false` | 0 |
| com.apple.mobile.battery | ExternalConnected | OK | CFBoolean | `true` | 0 |

---

## 6. Domain `com.apple.mobile.iTunes`

`GetValue(domain, NULL)` → CFDictionary count=2.

| Domain | Key | Status | Typ | Wert | err_code |
|--------|-----|--------|-----|------|----------|
| com.apple.mobile.iTunes | (null-key) | OK | CFDictionary | count=2 | 0 |
| com.apple.mobile.iTunes | FairPlayID | OK | CFData | length=25 | 0 |
| com.apple.mobile.iTunes | FairPlayGUID | OK | CFString | `[REDACTED-UDID]` | 0 |

---

## 7. Domain `com.apple.international`

`GetValue(domain, NULL)` → CFDictionary count=4.

| Domain | Key | Status | Typ | Wert | err_code |
|--------|-----|--------|-----|------|----------|
| com.apple.international | (null-key) | OK | CFDictionary | count=4 | 0 |
| com.apple.international | SupportedLocales | OK | CFArray | count=354 | 0 |
| com.apple.international | Language | OK | CFString | `de-AT` | 0 |
| com.apple.international | Locale | OK | CFString | `de_AT` | 0 |
| com.apple.international | SupportedLanguages | OK | CFArray | count=44 | 0 |

---

## 8. Domain `com.apple.fairplay`

| Domain | Key | Status | Typ | Wert | err_code |
|--------|-----|--------|-----|------|----------|
| com.apple.fairplay | (null-key) | OK | CFDictionary | count=0 | 0 |

Keine DICT_ENTRY-Keys.

---

## 9. Domain `com.apple.mobile.internal`

`GetValue(domain, NULL)` → CFDictionary count=3.

| Domain | Key | Status | Typ | Wert | err_code |
|--------|-----|--------|-----|------|----------|
| com.apple.mobile.internal | (null-key) | OK | CFDictionary | count=3 | 0 |
| com.apple.mobile.internal | IsInternal | OK | CFBoolean | `false` | 0 |
| com.apple.mobile.internal | CarrierBuild | OK | CFBoolean | `false` | 0 |
| com.apple.mobile.internal | UIBuild | OK | CFBoolean | `true` | 0 |

---

## 10. Service-Metadaten

### 10.1 Über Lockdown GetValue in diesem Lauf

Keine Service-Namen oder ServiceVersion-Felder in den abgefragten Domains. `AMDeviceStartService` nicht aufgerufen.

### 10.2 RSD-Liste (`remotectl show ncm-1`, nur Auflisten)

| Service | Quelle |
|---------|--------|
| `com.apple.mobile.lockdown.remote.untrusted` | RSD |
| `com.apple.internal.dt.coredevice.untrusted.tunnelservice` | RSD |
| `com.apple.mobile.insecure_notification_proxy.remote` | RSD |
| `com.apple.mobile.insecure_notification_proxy.shim.remote` | RSD |
| `com.apple.osanalytics.logTransfer` | RSD |

Local Services: `com.apple.osanalytics.logTransfer`, `com.apple.osanalytics.logRelay`.

---

## 11. Fehlgeschlagen / unerwartet

Keine. Alle dokumentierten Abfragen `status=OK`, `err_code=0`. `PROBE_END unexpected=no`.

---

## 12. Nicht ausgeführt

StartService, SetValue, RemoveValue, Pair/Unpair, Tunnel, Relay, Netcat, SSH, Dateiübertragung, Reboot, Restore; Domains aus §1 mit „nein“.

---

## 13. Export

`exports/homepod_lockdown_domains.zip`: Bericht, `lockdown_domains_probe.c`, geschwärzte Logs; keine Binärdatei.
