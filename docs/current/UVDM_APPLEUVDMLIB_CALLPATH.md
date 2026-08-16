# AppleUVDMLib → AppleUVDMEndpointInterface — Aufrufpfad-Analyse

**Stand:** 2026-08-02  
**Quellen:** Live-Mac `AppleUVDM.kext` / `AppleUVDMLib.plugin` · Live-`ioreg` (HomePod an USB-C) · Kernelcache-Strings `H_IPSW1_full`  
**Policy:** nur Rekonstruktion · keine Selector-Bruteforce · keine unbekannten Writes

---

## Label

| Symbol | Bedeutung |
|--------|-----------|
| ✓ | **BELEGT** (Plist/nm/ioreg/Kernel-Strings) |
| ⚠ | **WAHRSCHEINLICH** (starke Indizien) |
| ? | **UNGEKLÄRT** |

---

## 1. Wahrscheinlichste Architektur

```
USB-C Port / CC
  └─ IOPortTransportComponentCC                    ✓ (IOProviderClass des Protocols)
       └─ IOPortTransportProtocolAppleUVDM         ✓ Live: Product=HomePod, VID=1452 (0x05AC), PID=30464 (0x7700)
            └─ AppleUVDMEndpoint  (z. B. DataEP1)  ✓
                 ├─ IOCFPlugInTypes → AppleUVDMLib.plugin + UUID 10903A4F-…   ✓
                 └─ IOUserClientClass = AppleUVDMUserClient                  ✓
```

**Userspace-Legitim-Pfad (Rekonstruktion):**

```
1. Registry: finde AppleUVDMEndpoint (nicht das Protocol allein)
2. IOCreatePlugInInterfaceForService(endpoint, kIOCFPlugInInterfaceID / UUID 10903A4F-…)
     → lädt CFPlugIn AppleUVDMLib.plugin
     → Factory AppleUVDMLibFactory
3. QueryInterface → AppleUVDMLib-VTable (openEndpoint, readAccess, …)
4. Start (IOCFPlugIn)
     → IOServiceOpen(endpoint, type=0) → AppleUVDMUserClient   ✓ Disasm startStatic @0x928 (UVDM-RE-001)
5. QueryInterface → AppleUVDMLib-VTable; openEndpoint()
     → IOConnectCallScalarMethod(sel=0)   ✓ Disasm openEndpoint @0x9b0
6. readAccess / writeAccess / readStream / writeStream / getTransportParameters / lockBus / unlockBus
     → IOConnectCallScalarMethod / IOConnectCallStructMethod (sel 1–7 / struct 6)   ✓ UVDM-RE-001 Selector-Map
```


**Warum `IOServiceOpen(IOPortTransportProtocolAppleUVDM)` scheitert:**  
Das Protocol ist Transport-/Enum-Schicht. Der UserClient hängt am **Endpoint** (`IOUserClientClass` auf `DataEP1`). Direct-Open auf dem Protocol = falscher Provider → `unsupported function` ist **konsistent** mit dem Modell (✓ Beobachtung User + ✓ Registry-Properties).

---

## 2. Provider- / Plugin-Erzeugungspfad (konkret)

### Kernel setzt Plugin-Hinweise am Endpoint ✓

Live-`ioreg` auf `DataEP1` (`AppleUVDMEndpoint`):

| Property | Wert |
|----------|------|
| `IOCFPlugInTypes` | `{ "<UUID>" = "AppleUVDM.kext/Contents/PlugIns/AppleUVDMLib.plugin" }` |
| `IOUserClientClass` | `AppleUVDMUserClient` |
| `Protocol Type` | `IECS Protocol` |
| `Protocol ID` | `4` |

Kernel-Strings (`kernelcache_decompressed.strings.txt` ~75589–75597):  
setzt `IOUserClientClass`, Pfad `AppleUVDM.kext/PlugIns/AppleUVDMLib.plugin`, UUID `10903A4F-…`, Key `IOCFPlugInTypes`.

### Plugin-Bundle ✓

`/System/Library/Extensions/AppleUVDM.kext/Contents/PlugIns/AppleUVDMLib.plugin/Contents/Info.plist`:

| Key | Wert |
|-----|------|
| `CFPlugInFactories` | `<UUID>` → `AppleUVDMLibFactory` |
| `CFPlugInTypes` | Type-UUID `<UUID>` → Factory oben |
| `Personality.IOProviderClass` | `AppleUVDMEndpointInterface` |

### Library-Exports / Imports ✓ (`nm`)

- Factory: `_AppleUVDMLibFactory`
- VTables: `sIOCFPlugInVTable`, `sAppleUVDMLibVTable`
- IOCFPlugIn-Lifecycle: `probeStatic`, `startStatic`, `stopStatic`, `queryInterfaceStatic`, `addRefStatic`, `releaseStatic`
- API: `openEndpoint`, `closeEndpoint`, `readAccess`, `writeAccess`, `readStream`, `writeStream`, `getTransportParameters`, `lockBus`, `unlockBus`
- Imports: `CFPlugInAddInstanceForFactory`, `CFPlugInRemoveInstanceForFactory`, `IOServiceOpen`, `IOConnectCallScalarMethod`, `IOConnectCallStructMethod`

### HomePod unter UVDM ✓ (Live)

`IOPortTransportProtocolAppleUVDM`:

- `Product` = `HomePod`
- `Vendor ID` = `1452` = **0x05AC**
- `Product ID` = `30464` = **0x7700**
- `ParentTransportTypeDescription` = `Port-USB-C@1/CC`
- `Description` = `Port-USB-C@1/CC/SOP/AppleUVDM`
- `Number of Data EPs` = `1`

Zusätzlich Metadata-Pfad mit `Product ID (SOP)=30464`, `Vendor ID (SOP)=1452` ✓

---

## 3. CFPlugIn vs IOCFPlugIn vs IOUserClient

| Mechanismus | Rolle | Status |
|-------------|--------|--------|
| **CFPlugIn** | Bundle-Load / Factory (`AppleUVDMLibFactory`) | ✓ |
| **IOCFPlugInInterface** | Standard-IOKit-Userspace-Plugin (`sIOCFPlugInVTable`, UUID in `IOCFPlugInTypes`) | ✓ |
| **AppleUVDMLib-Interface** | Fach-API (`sAppleUVDMLibVTable`, openEndpoint/…) | ✓ |
| **IOUserClient (`AppleUVDMUserClient`)** | Kernel-Kanal nach `openEndpoint` / IOConnect* | ✓ Property + Kernel-Klasse; ⚠ exakter Open-Zeitpunkt in Lib |
| Direct `IOServiceOpen` auf Protocol | **nicht** der Legitim-Pfad | ✓ Negativ (User) |

**Antwort Aufgabe 3:** Es ist **beides** — klassisches **IOCFPlugIn/CFPlugIn** zum Erzeugen der Lib-Instanz am Endpoint, und darunter ein **IOUserClient** für die eigentlichen Calls. Nicht „nur“ eines von beiden.

`AppleUVDMEndpointInterface` (Personality) vs. Registry-Klasse `AppleUVDMEndpoint`:  
Personality nennt die Interface-Klasse; live erscheint der Node als `AppleUVDMEndpoint`. Kernel hat beide `site.*`-Namen. **WAHRSCHEINLICH** Interface/C++-Beziehung bzw. Matching-Name; für den Plugin-Pfad zählt die **IOCFPlugInTypes**-Property am Endpoint-Node ✓.

---

## 4. Fakten vs. Vermutungen

### ✓ BELEGT

- HomePod erscheint als AppleUVDM über CC (`Port-USB-C@1/CC`), VID `0x05AC`, PID `0x7700`.
- Protocol-Open unsupported (User-Messung) passt zu fehlendem UserClient am Protocol.
- Endpoint trägt `IOCFPlugInTypes` + `IOUserClientClass`.
- Lib ist CFPlugIn + IOCFPlugIn + IOConnect*-Backend.
- Kernel verlangt Entitlement-String `com.apple.private.AppleUVDMUserClient.access` (String vorhanden).
- UserClient-Methoden-Namen deckungsgleich mit Lib-API: `readAccess`, `writeAccess`, `readStream`, `writeStream`, `getTransportParameters`, `lockBus`, `unlockBus`, `open`, `close`.
- DataEP1: Protocol Type **IECS Protocol**, ID **4**.

### ⚠ WAHRSCHEINLICH

- `openEndpoint` → Scalar-Selector **0** auf bereits in `startStatic` geöffneten Connect (nicht erneut `IOServiceOpen`).
- Erfolgreicher Open braucht Entitlement `com.apple.private.AppleUVDMUserClient.access` und/oder admin (Kernel-Strings) — siehe `UVDM_USERCLIENT_ACCESS_CHECK.md`.
- IECS auf dem HomePod-EP ist Apple-interner Nebenkanal über PD/UVDM — **nicht** SecureROM-DFU/`0x1227`.
- IOConnect-Selectoren 0–7 aus Lib-Disassembly — siehe `UVDM_SELECTOR_MAP_STATIC.md`.

### ? UNGEKLÄRT

- Exakte boolesche Verknüpfung Entitlement vs. Admin in `initWithTask` (Kernel-Binary nicht auf Disk).
- Feldlayout `AppleUVDMTransportParameters`.
- Ob `writeAccess`/`writeStream` ohne Entitlement überhaupt erreichbar sind (Open scheitert vorher).
- Inhalt/Semantik der IECS-Payloads am HomePod.
- Beziehung UVDM/`0x7700` zum SecureROM-`InputVector` (FQ-001) — **kein** Beleg für Bootpfad-Steuerung.
- Legitimer Consumer-Userspace-Client mit dem Entitlement.

---

## 5. Nächste Schritte — nur passiv / read-only

1. **Registry-Snapshot speichern** (bereits teilweise live):  
   `ioreg -r -c IOPortTransportProtocolAppleUVDM -l -w0` und `-c AppleUVDMEndpoint` → Evidence-Run.
2. **Plugin-UUID-Verifikation:** UUID am Endpoint == `CFPlugInTypes` in Info.plist (bereits ✓ — dokumentieren).
3. **Read-only Prozess-Scan:** welche Apple-Prozesse die Lib geladen haben (`vmmap`/`lsof` auf `AppleUVDMLib`) — keine Calls.
4. **Codesign/Entitlements der legitimen Clients** lesen (`codesign -d --entitlements :- /path/to/client`) — nur Anzeige, welche Binaries `AppleUVDMUserClient.access` tragen.
5. **`getTransportParameters`-Semantik** nur aus Headers/Strings/Symbolen ableiten — kein Call ohne Entitlement-Testplan.
6. Optional: **IOCFPlugIn create** in einem **eigenen** Tool nur bis `QueryInterface`/`probe`/`start` **ohne** `openEndpoint`, wenn sandbox/Entitlement das erlaubt — Abbruch vor Write-APIs.

**Nicht tun:** Selector-Bruteforce, blinde `writeAccess`/`writeStream`, Protocol-Open-Wiederholungen als „Exploit“.

---

## 6. Ein-Satz-Fazit

Der legitime Pfad ist **IOCFPlugIn/CFPlugIn auf `AppleUVDMEndpoint` → AppleUVDMLib → (openEndpoint) AppleUVDMUserClient → IOConnect\***, nicht `IOServiceOpen` auf `IOPortTransportProtocolAppleUVDM`.

---

*Related live node: `Port-USB-C@1/CC/SOP/AppleUVDM` · `DataEP1` · PID `0x7700`*
