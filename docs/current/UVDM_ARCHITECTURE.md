# UVDM Architecture (AppleUVDM)

**Mission:** UVDM-RE-001  
**Stand:** 2026-08-02  
**Policy:** nur statisch / passiv

## Label

| Symbol | Bedeutung |
|--------|-----------|
| **BELEGT** | Datei/Property/Disasm/Registry |
| **STARKE INFERENZ** | konsistent, aber nicht direkt disassembliert im Kernel |
| **UNBEKANNT** | fehlt |

---

## Stack (Host macOS ↔ Gerät)

```
USB-C Port (CC)
  └─ IOPortTransportComponentCC                          BELEGT (IOProviderClass)
       └─ IOPortTransportProtocolAppleUVDM               BELEGT (IOClass)
            │  Product / VID / PID / Number of Data EPs
            └─ AppleUVDMEndpoint (DataEP1, …)            BELEGT
                 ├─ IOCFPlugInTypes → AppleUVDMLib.plugin
                 └─ IOUserClientClass = AppleUVDMUserClient
```

### Live HomePod (Port-USB-C@1)

Quelle: `artifacts/uvdm_ioreg_live.txt` / `ioreg -r -c IOPortTransportProtocolAppleUVDM`

| Property | Wert | Status |
|----------|------|--------|
| Product | HomePod | BELEGT |
| Vendor ID | 1452 (`0x05AC`) | BELEGT |
| Product ID | 30464 (`0x7700`) | BELEGT |
| Number of Data EPs | 1 | BELEGT |
| Number of VDOs | 3 | BELEGT |
| EP Length (Protocol) | 44 | BELEGT |
| Child | DataEP1 / `AppleUVDMEndpoint` | BELEGT |
| DataEP1 Protocol Type | IECS Protocol | BELEGT |
| DataEP1 Protocol ID | 4 | BELEGT |
| DataEP1 EP Length | 76 | BELEGT |
| DataEP1 Number of VDOs | 0 | BELEGT |

Zusätzlich am selben Host: zweites `AppleUVDM` (Port-USB-C@2, Power Adapter) mit DataEP1/DataEP2 — BELEGT live.

---

## Userspace vs Kernel

| Schicht | Artefakt | Rolle |
|---------|----------|--------|
| CFPlugIn Bundle | `AppleUVDMLib.plugin` | Factory + Interfaces |
| IOCFPlugIn | `sIOCFPlugInVTable` | Probe/Start/Stop |
| Fach-API | `sAppleUVDMLibVTable` | open/close/read/write/… |
| Kernel Transport | `IOPortTransportProtocolAppleUVDM` (AppleUVDMDriver) | Enum/UVDM über CC |
| Kernel Endpoint | `AppleUVDMEndpoint` (AppleUVDM) | EP-Metadaten + Plugin-Property |
| Kernel UC | `AppleUVDMUserClient` | IOConnect*-Kanal |

**Hinweis Disk:** `AppleUVDM.kext` und `AppleUVDMDriver.kext` liefern auf diesem System **keine** `MacOS/`-Binaries (nur Info.plist + Signatur-Stubs); der Code steckt in der Kernelcollection. Userspace-Plugin ist vollständig auf Disk.  
Quellen: `ls` kext Contents; `kmutil inspect` Einträge in `UVDM_DEEP_DIVE/01_kmutil_inspect.txt`.

---

## Legitimer Call-Path

Siehe `docs/UVDM_VTABLE_MAP.md` und `docs/UVDM_RE_001_REPORT.md`.

Kurz:

1. Match `AppleUVDMEndpoint` (nicht Protocol allein)
2. `IOCreatePlugInInterfaceForService` + Type-UUID `10903A4F-…`
3. `QueryInterface` → AppleUVDMLib-Interface UUID `BDD21D9A-…`
4. **`Start`** → `IOServiceOpen(endpoint, type=0)` → `AppleUVDMUserClient` (**hier** Privilege-Check)
5. `openEndpoint` → `IOConnectCallScalarMethod(sel=0)`
6. weitere Methoden → Scalar/Struct-Selectoren 1–7

Korrektur gegenüber älterer Annahme: `IOServiceOpen` liegt in **`startStatic`**, nicht in `openEndpoint` — BELEGT Disasm `UVDM_LIB_RE/08_disassembly.txt` @ `0x928` / `0x9b0`.

---

## Protokoll-Typen (Kernel-Stringtabelle)

Aus `kernelcache_decompressed.strings.txt` (adjacent list @ ~75608–75614):

| ID (Inferenz 0-basiert) | Name | Status |
|-------------------------|------|--------|
| 0 | EP Unused | BELEGT String |
| 1 | Discovery | BELEGT String |
| 2 | Charger FW Update Protocol | BELEGT String |
| 3 | Charger Telemetry Update | BELEGT String |
| 4 | **IECS Protocol** | BELEGT String + Live Protocol ID=4 |
| 5 | Diagnostic Tester | BELEGT String |
| 6 | Charger Authentication | BELEGT String |
| 7 | Reserved | BELEGT String |

Zuordnung ID→Name: **STARKE INFERENZ** (Reihenfolge der Stringtabelle + Live `Protocol ID=4` ↔ `IECS Protocol`).

---

## Abhängigkeiten (Kext Info.plist)

**AppleUVDMDriver** (`com.apple.driver.AppleUVDMDriver`):

- Provider: `IOPortTransportComponentCC`
- Class: `IOPortTransportProtocolAppleUVDM`
- Libraries: AppleHPM, AppleUVDM, IOAccessoryManager, IOPortFamily, kpi.*

**AppleUVDM** (`com.apple.driver.AppleUVDM`): kpi.* only (Endpoint/UserClient-Träger)

**AppleUVDMLib**: CoreFoundation, IOKit, libc++, libSystem
