# UVDM-RE-001 Report — AppleUVDMLib.plugin vollständig kartiert

**Datum:** 2026-08-02  
**Scope:** statisch + passiv (Registry live, keine Selector-Ausführung / kein Bypass)  
**Eingaben:** `UVDM_DEEP_DIVE`, `UVDM_LIB_RE`, `Archiv.zip` (POD1-Proben), Registry/Live-`ioreg`, `docs/UVDM_APPLEUVDMLIB_CALLPATH.md`, Evidence-Kernelstrings

**Schwesterdokumente:**

| Doc | Inhalt |
|-----|--------|
| `docs/UVDM_ARCHITECTURE.md` | Stack / Registry |
| `docs/UVDM_VTABLE_MAP.md` | VTables + Signaturen |
| `docs/UVDM_USERCLIENT_ACCESS_CHECK.md` | `0xe00002c1` |
| `docs/UVDM_LEGITIMATE_CLIENTS.md` | Client-Suche |
| `docs/UVDM_SELECTOR_MAP_STATIC.md` | IOConnect-Selectoren |

**Artefakte:** `artifacts/uvdm_*.txt`, `artifacts/uvdm_client_candidates.csv`, `artifacts/uvdm_source_dumps/`

---

## 1. Plug-in-Inventar — BELEGT

### Bundle

| Feld | Wert |
|------|------|
| Pfad | `/System/Library/Extensions/AppleUVDM.kext/Contents/PlugIns/AppleUVDMLib.plugin` |
| Executable | `Contents/MacOS/AppleUVDMLib` |
| `CFBundleIdentifier` | `com.apple.driver.AppleUVDMLib` |
| Package | `BNDL` |
| Version | Short 1.0 / Bundle 1 |
| Min OS | 26.2 |
| SDK | `macosx26.2.internal` / DTPlatformBuild `25C52` |
| Personality `IOProviderClass` | `AppleUVDMEndpointInterface` |

### UUIDs

| Rolle | UUID |
|-------|------|
| Plug-in Type (`CFPlugInTypes` / `IOCFPlugInTypes`) | `<UUID>` |
| Factory | `<UUID>` → `AppleUVDMLibFactory` |
| IUnknown | `00000000-0000-0000-C000-000000000046` |
| `kIOCFPlugInInterfaceID` | `<UUID>` |
| AppleUVDMLib Interface | `<UUID>` |
| Mach-O LC_UUID | `<UUID>` |

Details: `artifacts/uvdm_uuid_map.txt`

### Mach-O

| Feld | Wert |
|------|------|
| Typ | MH_BUNDLE, thin **arm64e** |
| Flags | NOUNDEFS, DYLDLINK, TWOLEVEL, BINDS_TO_WEAK |
| Größe | 72400 Bytes (Nov 22 2025) |

### Signatur / Entitlements

| Feld | Wert |
|------|------|
| Authority | Software Signing → Apple Code Signing CA → Apple Root CA |
| TeamIdentifier | not set |
| Platform identifier | 26 |
| CodeDirectory flags | `0x0(none)` |
| Entitlements | keine (leeres/kein UVDM-Entitlement am Plugin) |

Quelle: `artifacts/uvdm_codesign.txt`

### Imports / Abhängigkeiten

`CoreFoundation`, `IOKit`, `libc++`, `libSystem` — siehe `artifacts/uvdm_imports.txt`.

Kritische IOKit-Imports: `IOServiceOpen`, `IOServiceClose`, `IOObjectConformsTo`, `IOConnectCallScalarMethod`, `IOConnectCallStructMethod`.

### Symbole

Export-Factory: `_AppleUVDMLibFactory`  
Priv-API + VTables: siehe `artifacts/uvdm_symbols.txt` / `UVDM_VTABLE_MAP.md`.

### Objective-C / C++ / COM

| Aspekt | Befund | Status |
|--------|--------|--------|
| Objective-C | keine ObjC-Klassen/Methoden in Symbole/cstring | BELEGT (nur C++/COM) |
| C++ | Klasse `AppleUVDMLibPriv`, typeinfo/vtable, ctor/dtor | BELEGT |
| COM/IUnknown | `_reserved` + QI/AddRef/Release in beiden VTables | BELEGT |
| CFPlugIn | Factory + `CFPlugInAddInstanceForFactory` | BELEGT |

cstring im Plugin: praktisch nur `"AppleUVDMEndpoint"` (+ typeinfo name).

---

## 2. CFPlugIn-Aufrufpfad — mit Kennzeichnung

```
IOCreatePlugInInterfaceForService(endpoint, typeUUID 10903A4F-…)
        BELEGT: Registry IOCFPlugInTypes + Info.plist CFPlugInTypes
    → lädt AppleUVDMLib.plugin / AppleUVDMLibFactory
        BELEGT: Info.plist Factories; Factory CFEqual auf Type-UUID
    → IOCFPlugInInterface (sIOCFPlugInVTable)
        BELEGT: VTable @0x8000; QI auf kIOCFPlugInInterfaceID
    → Probe: ConformsTo("AppleUVDMEndpoint")
        BELEGT: probeStatic @0x8e8
    → Start: IOServiceOpen(endpoint, type=0) → AppleUVDMUserClient
        BELEGT: startStatic @0x928 + Registry IOUserClientClass
        Privilege: siehe Access-Check-Doc  (STARKE INFERENZ Entitlement/Admin)
    → QueryInterface(BDD21D9A-…) → sAppleUVDMLibVTable
        BELEGT: queryInterfaceStatic @0x6f8
    → openEndpoint → IOConnectCallScalarMethod(sel=0)
        BELEGT: openEndpoint @0x9b0
    → weitere IOConnect* Selectoren 1–7
        BELEGT: Selector-Map
```

| Stufe | Kennzeichen |
|-------|-------------|
| IOCreatePlugInInterfaceForService | **BELEGT** (Property-Pfad; Aufruf selbst nicht live ausgeführt in dieser Mission) |
| IOCFPlugInInterface | **BELEGT** |
| QueryInterface → AppleUVDMLib | **BELEGT** |
| openEndpoint | **BELEGT** |
| IOServiceOpen | **BELEGT** in **Start**, nicht in openEndpoint |
| AppleUVDMUserClient | **BELEGT** Property + Kernel-Klassenstring |

---

## 3. VTable / Selectoren

Siehe `UVDM_VTABLE_MAP.md` und `UVDM_SELECTOR_MAP_STATIC.md`.  
Keine Methodensignaturen erfunden — nur nm/Disasm.

---

## 4. UserClient `0xe00002c1`

Siehe `UVDM_USERCLIENT_ACCESS_CHECK.md`.

Kern: Open-Pfad prüft **`com.apple.private.AppleUVDMUserClient.access`** und Admin/root („admin priviledge!“).

---

## 5. Legitime Clients

Siehe `UVDM_LEGITIMATE_CLIENTS.md`.  
**Kein** Consumer-Userspace-Client mit dem Entitlement gefunden.

---

## 6. IECS Protocol / Protocol ID 4 / DataEP1 / EP Length / VDOs

### BELEGT

| Fakt | Quelle |
|------|--------|
| Live HomePod `DataEP1`: `Protocol Type = "IECS Protocol"`, `Protocol ID = 4`, `EP Length = 76`, `Number of VDOs = 0` | `artifacts/uvdm_endpoints_live.txt` |
| Protocol-Node HomePod: `EP Length = 44`, `Number of VDOs = 3`, `Number of Data EPs = 1`, PID `0x7700` | `artifacts/uvdm_ioreg_live.txt` |
| Kernel-Stringtabelle enthält `IECS Protocol` in einer festen Namensliste mit Charger-Protokollen | KC strings ~75608+ |
| Andere Kernel-Strings: `AppleHPMIECS`, `readIECSReg`/`writeIECSReg`, `hpmIECSCommand`, `kIECSRegister*` in USB-C/HPM-Controller | KC strings |

### STARKE INFERENZ

- **Protocol ID 4** benennt den Endpoint-Typ **IECS Protocol** in Apples UVDM-Endpoint-Typenummerierung (Stringlisten-Index).  
- **IECS** im Apple-USB-C/HPM-Kontext = interner **Register-/Command-Kanal** (IECS-Register lesen/schreiben), hier über **UVDM Data-Endpoint** exponiert statt nur lokalem HPM.  
- HomePod exponiert genau **einen** Data-EP dieses Typs (`DataEP1`).

### HYPOTHESE / Spekulation (klar markiert)

- Nutzlast von IECS-über-UVDM steuert Zubehör-/PD-Nebenfunktionen (Diag, Auth, Telemetrie-Verwandtes) — **nicht belegt** für HomePod-Payload-Inhalte.  
- **Kein** Beleg, dass IECS/UVDM `0x7700` SecureROM-DFU (`0x1227`) oder Boot-InputVector steuert.  
- Unterschied Protocol `EP Length=44` vs Endpoint `76`: unterschiedliche Längenbegriffe (Transport-Max vs EP-Payload) — **UNBEKANNT** exakte Semantik.

### Number of VDOs

- Am Protocol: **3** VDOs (USB-PD Vendor Defined Objects / UVDM-Discovery) — BELEGT Registry + Metadata-Array in `POD1/homepod_ioport.plist`.  
- Am DataEP1: **0** — BELEGT; Endpoint trägt Typ/Länge, nicht die SOP-VDO-Liste.

---

## 7. Abschlussbericht

### 1. Zweifelsfrei bewiesen (BELEGT)

- HomePod erscheint als `IOPortTransportProtocolAppleUVDM` mit VID `0x05AC`, PID `0x7700`.  
- Endpoint `DataEP1` trägt Plugin-UUID, `AppleUVDMUserClient`, IECS Protocol ID 4, EP Length 76.  
- `AppleUVDMLib` ist CFPlugIn/IOCFPlugIn mit vollständiger VTable inkl. open/close/read/write/getTransportParameters/lock/unlock.  
- `IOServiceOpen` erfolgt in **`startStatic`**; `openEndpoint` = Scalar-Selector **0**.  
- Selector-Map 0–7 (+ Struct 6) aus Lib-Disassembly.  
- Kernel verlangt String-Entitlement `com.apple.private.AppleUVDMUserClient.access` und erwähnt Admin-Privilege am UserClient.  
- Protocol-Open → unsupported; Endpoint-Open ohne Privileg → `0xe00002c1` (User-Messung + Open-Ort belegt).

### 2. Starke Inferenzen

- Entitlement **und/oder** Admin sind die direkte Ursache von `0xe00002c1` in `initWithTask`.  
- Protocol-ID-Nummerierung = Reihenfolge der Kernel-Namensliste.  
- IECS-über-UVDM ≈ Remote-IECS-Registerkanal.  
- `getTransportParameters`-Struct ist klein (Userspace initial 4 Bytes).

### 3. Konkrete Zugriffsprüfung für `0xe00002c1`

**`AppleUVDMUserClient`-Open/`initWithTask`:** Gate über **`IOUserClientEntitlements` → `com.apple.private.AppleUVDMUserClient.access`**, plus Admin/root-Prüfung („does NOT have admin priviledge!“). Exakte AND/OR-Verknüpfung ohne Kernel-Disasm **UNBEKANNT**.

### 4. Legitimer Apple-Client

**Nicht gefunden** auf Consumer-OS/DSC. Plugin ist die API-Implementierung; der privilegierte Caller fehlt in den gescannten Pfaden (**UNBEKANNT**).

### 5. Erster kontrollierter read-only Test (wenn berechtigt)

**`getTransportParameters`** — Struct-Selector **6**, kein Write, feste kleine Out-Struktur.  
Voraussetzung: erfolgreiches PlugIn-`Start`/`IOServiceOpen` (Entitlement).  
Danach optional `openEndpoint` (sel 0) → `readAccess`/`readStream` — invasiver.

### 6. Fehlende Informationen

- Kernel-Disassembly `AppleUVDMUserClient::{initWithTask,externalMethod,…}`  
- `AppleUVDMTransportParameters`-Felder  
- Consumer- oder Internal-Client mit dem Entitlement  
- IECS-Payload-Semantik am HomePod  
- Ob weitere Selectoren >7 existieren  

### 7. Erstellte / veränderte Dateien

**Neu:**

- `docs/UVDM_RE_001_REPORT.md` (diese Datei)  
- `docs/UVDM_ARCHITECTURE.md`  
- `docs/UVDM_VTABLE_MAP.md`  
- `docs/UVDM_USERCLIENT_ACCESS_CHECK.md`  
- `docs/UVDM_LEGITIMATE_CLIENTS.md`  
- `docs/UVDM_SELECTOR_MAP_STATIC.md`  
- `artifacts/uvdm_symbols.txt`  
- `artifacts/uvdm_strings_relevant.txt`  
- `artifacts/uvdm_imports.txt`  
- `artifacts/uvdm_uuid_map.txt`  
- `artifacts/uvdm_client_candidates.csv`  
- `artifacts/uvdm_codesign.txt`  
- `artifacts/uvdm_ioreg_live.txt`  
- `artifacts/uvdm_endpoints_live.txt`  
- `artifacts/uvdm_source_dumps/UVDM_DEEP_DIVE/` (Kopie)  
- `artifacts/uvdm_source_dumps/UVDM_LIB_RE/` (Kopie)  

**Vorgänger (unverändert inhaltlich referenziert):** `docs/UVDM_APPLEUVDMLIB_CALLPATH.md` — Hinweis: Open-Zeitpunkt dort noch als „in openEndpoint ⚠“; **korrigiert** durch Disasm → `startStatic` (dieses Report-Set).
