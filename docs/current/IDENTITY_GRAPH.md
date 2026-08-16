# Identity Graph (redigiert)

# IDENTITY_GRAPH — TEST-006 (Offline)

**Erzeugt:** 2026-07-12T14:43:40.173142+00:00  
**Modus:** nur `exports/` · kein Netzwerk  
**Ziel:** <REDACTED_LOCAL_IP> / AudioAccessory5,1  
**Snapshots:** test004_pass1, test004_pass2, test003, test001, test005_probe  
**Datenbank:** `exports/test006_offline_identity_analyzer/identity_database.json`

## 1. Identifier-Klassifikation

| Feld | Stabilität | Scope | #Werte | Dienste |
|------|------------|-------|--------|---------|
| `am` | konstant | dienstspezifisch | 1 | raop |
| `btaddr` | temporär | dienstspezifisch | 3 | airplay |
| `c#` | konstant | dienstspezifisch | 1 | hap |
| `ci` | konstant | dienstspezifisch | 1 | hap |
| `deviceid` | konstant | dienstspezifisch | 1 | airplay |
| `dnssd_cert_cn` | konstant | dienstspezifisch | 1 | probe |
| `features` | konstant | dienstspezifisch | 1 | airplay |
| `fex` | konstant | dienstspezifisch | 1 | airplay |
| `ff` | konstant | dienstspezifisch | 1 | hap |
| `flags` | konstant | dienstspezifisch | 1 | airplay |
| `ft` | konstant | dienstspezifisch | 1 | raop |
| `gid` | temporär | dienstspezifisch | 1 | airplay |
| `hostname` | konstant | dienstübergreifend_identisch | 1 | airplay, companion, hap, raop |
| `id` | konstant | dienstspezifisch | 1 | hap |
| `instance_name` | temporär | dienstübergreifend | 3 | airplay, companion, hap, raop |
| `ip` | konstant | dienstübergreifend_identisch | 1 | airplay, companion, hap, raop |
| `md` | temporär | dienstübergreifend | 2 | hap, raop |
| `model` | konstant | dienstspezifisch | 1 | airplay |
| `osvers` | konstant | dienstspezifisch | 1 | airplay |
| `ov` | konstant | dienstspezifisch | 1 | raop |
| `pi` | konstant | dienstspezifisch | 1 | airplay |
| `pk` | konstant | dienstübergreifend_identisch | 1 | airplay, raop |
| `protovers` | konstant | dienstspezifisch | 1 | airplay |
| `psi` | konstant | dienstspezifisch | 1 | airplay |
| `pv` | konstant | dienstspezifisch | 1 | hap |
| `raop_instance_id` | konstant | dienstspezifisch | 1 | raop |
| `rpAD` | temporär | dienstspezifisch | 2 | companion |
| `rpBA` | temporär | dienstspezifisch | 2 | companion |
| `rpFl` | konstant | dienstspezifisch | 1 | companion |
| `rpHA` | temporär | dienstspezifisch | 2 | companion |
| `rpHI` | temporär | dienstspezifisch | 2 | companion |
| `rpHN` | temporär | dienstspezifisch | 2 | companion |
| `rpMac` | konstant | dienstspezifisch | 1 | companion |
| `rpMd` | konstant | dienstspezifisch | 1 | companion |
| `rpVr` | konstant | dienstspezifisch | 1 | companion |
| `s#` | konstant | dienstspezifisch | 1 | hap |
| `server_banner` | konstant | dienstspezifisch | 1 | probe |
| `sf` | temporär | dienstübergreifend | 2 | hap, raop |
| `sh` | konstant | dienstspezifisch | 1 | hap |
| `srcvers` | konstant | dienstspezifisch | 1 | airplay |
| `vs` | konstant | dienstspezifisch | 1 | raop |
| `vv` | konstant | dienstübergreifend_identisch | 1 | airplay, raop |

## 2. deviceid-Graph

```
deviceid = <REDACTED_MAC>
 ├─ AirPlay   deviceid          → direkt
 ├─ RAOP      instance-prefix   → E66BF76214D9  (MATCH deviceid ohne ':')
 ├─ Companion (kein deviceid)   → nur rpMd=AudioAccessory5,1 parallel
 └─ HAP       id               → <REDACTED_MAC>  (ungleich)
```

## 3. Rotierende Felder

### `rpHN`
- Dienste: ['companion']
- Distinct: 2
  - `test004_pass1`: `<REDACTED>`
  - `test001`: `<REDACTED>`

### `rpHA`
- Dienste: ['companion']
- Distinct: 2
  - `test004_pass1`: `<REDACTED>`
  - `test001`: `<REDACTED>`

### `rpAD`
- Dienste: ['companion']
- Distinct: 2
  - `test004_pass1`: `<REDACTED>`
  - `test001`: `<REDACTED>`

### `rpHI`
- Dienste: ['companion']
- Distinct: 2
  - `test004_pass1`: `<REDACTED>`
  - `test001`: `<REDACTED>`

### `rpBA`
- Dienste: ['companion']
- Distinct: 2
  - `test004_pass1`: `<REDACTED_MAC>`
  - `test001`: `<REDACTED_MAC>`

### `gid`
- Dienste: ['airplay']
- Distinct: 1
  - `test004_pass1`: `<REDACTED_UUID>+<REDACTED_UUID>`

### `btaddr`
- Dienste: ['airplay']
- Distinct: 3
  - `test004_pass1`: `<REDACTED_MAC>`
  - `test003`: `<REDACTED_MAC>`
  - `test001`: `<REDACTED_MAC>`

## 4. Logische Gruppen

### AirPlay↔RAOP Identität
- Felder: `deviceid`, `raop_instance_id`, `pk`, `features/ft`, `flags/sf`, `srcvers/vs`, `osvers/ov`, `model/am`
- Basis: gleiche oder abgeleitete Werte in AirPlay und RAOP

### Companion Continuity-Set
- Felder: `rpHN`, `rpHA`, `rpAD`, `rpHI`, `rpBA`
- Basis: rotieren gemeinsam zwischen Sessions; rpMac/rpFl/rpMd/rpVr konstant

### AirPlay Session-Set
- Felder: `gid`, `btaddr`
- Basis: ändern zwischen Sessions; nicht in Companion/RAOP/HAP

### HAP Accessory-Set
- Felder: `id`, `c#`, `ff`, `md`, `sh`, `ci`, `s#`, `pv`
- Basis: nur _hap._tcp; id ≠ deviceid/rpBA/btaddr

### Geräte-Konstanten
- Felder: `deviceid`, `pi`, `psi`, `pk`, `model/rpMd/am`, `ip`
- Basis: über Snapshots unverändert (im erfassten Zeitraum)

## 5. Nur ein Dienst vs. mehrere

### Ausschließlich ein Dienst

- `am` → raop
- `btaddr` → airplay
- `c#` → hap
- `ci` → hap
- `deviceid` → airplay
- `features` → airplay
- `fex` → airplay
- `ff` → hap
- `flags` → airplay
- `ft` → raop
- `gid` → airplay
- `id` → hap
- `model` → airplay
- `osvers` → airplay
- `ov` → raop
- `pi` → airplay
- `protovers` → airplay
- `psi` → airplay
- `pv` → hap
- `raop_instance_id` → raop
- `rpAD` → companion
- `rpBA` → companion
- `rpFl` → companion
- `rpHA` → companion
- `rpHI` → companion
- `rpHN` → companion
- `rpMac` → companion
- `rpMd` → companion
- `rpVr` → companion
- `s#` → hap
- `sh` → hap
- `srcvers` → airplay
- `vs` → raop

### Mehrere Dienste

- `hostname` → airplay, companion, hap, raop (identisch)
- `instance_name` → airplay, companion, hap, raop (Werte/Aliase)
- `ip` → airplay, companion, hap, raop (identisch)
- `md` → hap, raop (Werte/Aliase)
- `pk` → airplay, raop (identisch)
- `sf` → hap, raop (Werte/Aliase)
- `vv` → airplay, raop (identisch)

## 6. Kurz: konstant / temporär / dienstspezifisch

**konstant:** `am`, `c#`, `ci`, `deviceid`, `dnssd_cert_cn`, `features`, `fex`, `ff`, `flags`, `ft`, `hostname`, `id`, `ip`, `model`, `osvers`, `ov`, `pi`, `pk`, `protovers`, `psi`, `pv`, `raop_instance_id`, `rpFl`, `rpMac`, `rpMd`, `rpVr`, `s#`, `server_banner`, `sh`, `srcvers`, `vs`, `vv`

**temporär:** `btaddr`, `gid`, `instance_name`, `md`, `rpAD`, `rpBA`, `rpHA`, `rpHI`, `rpHN`, `sf`

**dienstspezifisch:** `am`, `btaddr`, `c#`, `ci`, `deviceid`, `dnssd_cert_cn`, `features`, `fex`, `ff`, `flags`, `ft`, `gid`, `id`, `model`, `osvers`, `ov`, `pi`, `protovers`, `psi`, `pv`, `raop_instance_id`, `rpAD`, `rpBA`, `rpFl`, `rpHA`, `rpHI`, `rpHN`, `rpMac`, `rpMd`, `rpVr`, `s#`, `server_banner`, `sh`, `srcvers`, `vs`

## Quellen (exports)

- `exports/ota_test001_baseline_20260712_155717/L_airplay_wz2.txt`
- `exports/ota_test001_baseline_20260712_155717/L_companion_wz2.txt`
- `exports/test003_companion_inventory/L_airplay_<REDACTED_HOSTNAME>_pass1.txt`
- `exports/test003_companion_inventory/inventory.json`
- `exports/test004_cross_service_identity/analysis.json#pass1`
- `exports/test004_cross_service_identity/analysis.json#pass2`
- `exports/test005_pod_probe_response/`
