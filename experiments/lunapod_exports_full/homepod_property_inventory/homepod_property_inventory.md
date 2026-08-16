# Property-Inventory — Lockdown + remotectl (read-only)

**Datum:** 2026-07-10  
**Zeitstempel:** `20260710_160902`  
**Kandidaten:** 144 (Präfix-Filter auf Host-Strings)  
**Modus:** read-only; kein SetValue/Reboot/Restore/Recovery

---

## Methodik

| Kanal | API | Gerätewert? |
|-------|-----|-------------|
| **lockdown** | `AMDeviceCopyValue` (Session über MobileDevice) | ja — direkter Lockdown-GetValue |
| **remotectl** | `remotectl get-property ncm-1 <key>` | ja — RSD-Geräte-Property-Cache |

**Host-String** = Name in `MobileDevice` / `AMPDevicesAgent` via `strings` — **nicht** automatisch am Gerät lesbar.

Kandidatenquellen:
- `MobileDevice.framework` (`strings`)
- `AMPDevicesAgent` (`strings`)
- `remotectl show ncm-1` (bekannte Properties, Präfix-Filter)

Präfixe: `Boot`, `iBoot`, `Firmware`, `Production`, `Security`, `Recovery`, `Restore`, `Image4`, `Nonce`, `Silicon`, `Hardware`, `USB`

Zusätzlich eine bekannte Domain-Property: `com.apple.disk_usage` / `AmountRestoreAvailable`.

---

## Ergebnisübersicht

| Metrik | lockdown | remotectl |
|--------|----------|-----------|
| Kandidaten abgefragt | 144 | 144 |
| Lesbar (OK) | **13** | **15** |
| Nicht lesbar | 131 | 129 |

**Silicon\***: Kein PascalCase-Kandidat in den Host-Strings gefunden.

---

## Am Gerät lesbare Properties (nicht sensitiv)

### Beide Kanäle bestätigen

| Key | Name-Quelle | Domain | lockdown Typ/Wert | remotectl Wert |
|-----|-------------|--------|-------------------|----------------|
| `Image4CryptoHashMethod` | MobileDevice_strings | (global) | CFString `sha2-384` | `sha2-384` |
| `Image4Supported` | MobileDevice_strings | (global) | CFBoolean `true` | `true` |
| `SecurityDomain` | MobileDevice_strings | (global) | CFNumber `1` | `1` |
| `EffectiveSecurityModeAp` | remotectl_show_ncm1 | (global) | CFBoolean `true` | `true` |
| `EffectiveSecurityModeSEP` | remotectl_show_ncm1 | (global) | CFBoolean `true` | `true` |
| `CertificateSecurityMode` | remotectl_show_ncm1 | (global) | CFBoolean `true` | `true` |
| `EffectiveProductionStatusAp` | remotectl_show_ncm1 | (global) | CFBoolean `true` | `true` |
| `EffectiveProductionStatusSEP` | remotectl_show_ncm1 | (global) | CFBoolean `true` | `true` |
| `CertificateProductionStatus` | remotectl_show_ncm1 | (global) | CFBoolean `true` | `true` |
| `HardwarePlatform` | remotectl_show_ncm1 | (global) | CFString `t8006` | `t8006` |

### Nur lockdown

| Key | Name-Quelle | Domain | Typ | Wert |
|-----|-------------|--------|-----|------|
| `HardwareModel` | MobileDevice_strings | (global) | CFString | `B520AP` |
| `ProductionSOC` | MobileDevice_strings | (global) | CFBoolean | `true` |
| `AmountRestoreAvailable` | MobileDevice_strings | `com.apple.disk_usage` | CFNumber | `29373861888` |

### Nur remotectl

| Key | Name-Quelle | Domain | Wert |
|-----|-------------|--------|------|
| `RestoreLongVersion` | remotectl_show_ncm1 | (global) | `23.12.471.0.0,0` |
| `OSInstallEnvironment` | remotectl_show_ncm1 | (global) | `false` |
| `SigningFuse` | remotectl_show_ncm1 | (global) | `true` |
| `HWModel` | remotectl_show_ncm1 | (global) | `B520AP` |
| `HWModelDescriptionForUserVisibility` | remotectl_show_ncm1 | (global) | `B520AP` |

---

## Sensitive Keys (nur vorhanden/nicht vorhanden)

| Key | lockdown | remotectl |
|-----|----------|-----------|
| `BootSessionUUID` | nicht vorhanden | **vorhanden** (Wert geschwärzt) |
| `BootUUID` | nicht vorhanden | nicht vorhanden |
| `USBSerialNumber` | nicht vorhanden | nicht vorhanden |
| `USB_ETHER_MAC` | nicht vorhanden | nicht vorhanden |

---

## Host-Strings ohne Gerätewert (Auswahl nach Präfix)

Die meisten `Boot*`, `iBoot*`, `Firmware*`, `RecoveryOS*`, `Restore*` Namen aus **MobileDevice_strings** sind Restore-Host-interne Schlüssel — am gepairten HomePod weder über Lockdown noch über `remotectl get-property` lesbar (`NOT_FOUND` / `NULL_value`).

Beispiele (beide Kanäle negativ):
- `BootArgs`, `BootImageFile`, `iBoot`, `iBootData`
- `FirmwarePreflightInfo`, `FirmwareUpdaterData`
- `RecoveryOS`, `RecoveryOSiBoot`, `RecoveryMode`
- `RestoreKernelCache`, `RestoreOptions`, `RestoreSEP`
- `USBMux*`, `USBCFWData` (API-/Host-Interna, keine Lockdown-Properties)

---

## Einordnung

| Thema | Befund |
|-------|--------|
| **iBoot-Version** | Kein lesbarer Key unter den Präfixen |
| **SecureROM / CPRV / CPFM** | Keine Kandidaten mit diesen Namen in Host-Strings; `ProductionSOC=true` (lockdown) |
| **Board/Chip** | `HardwarePlatform=t8006`; `HardwareModel=B520AP` (lockdown) — `BoardId`/`ChipID` außerhalb dieses Präfix-Laufs |
| **Recovery/Restore** | `RestoreLongVersion` (remotectl); `AmountRestoreAvailable` (lockdown Domain); `OSInstallEnvironment=false` |
| **USB** | Keine lesbare USB-Property unter Präfix `USB*` |

---

## Artefakte

| Datei | Inhalt |
|-------|--------|
| `homepod_property_inventory.md` | dieser Bericht |
| `property_inventory_candidates.tsv` | 144 Kandidaten mit `key_source` |
| `property_inventory_probe.c` | Lockdown-Probe |
| `run_property_inventory_once.sh` | Orchestrierung |
| `live_remotectl_redacted.txt` | bereinigtes remotectl-Log |
| `live_lockdown_redacted.txt` | bereinigtes Lockdown-Log |

Logs (roh): `logs/raw/20260710_160902_property_inventory_*.stdout.txt`
