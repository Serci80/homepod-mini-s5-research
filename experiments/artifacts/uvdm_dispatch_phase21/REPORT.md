# MISSION PHASE 2.1 – AppleUVDMUserClient Dispatch Reconstruction

**Datum:** 2026-08-02  
**Artefakte:** `artifacts/uvdm_dispatch_phase21/`  
**Binaries:** `com.apple.driver.AppleUVDM` (UC), `com.apple.driver.AppleUVDMDriver` (Endpoint/Ace), `com.apple.driver.AppleHPM` (atomic4CC)  
**KC:** AudioAccessory / HomePod-extrahiert (gleiche Klassenfamilie wie Mac-Host)

---

## Kurzfazit

1. **`externalMethod`** leitet an `IOUserClient2022::dispatchExternalMethod` mit **7** Einträgen (`dispatchArray`).  
2. Selektoren **0–6** sind vollständig: `_open`, `_close`, `readAccess`, `readStream`, `writeAccess`, `writeStream`, `getTransportParameters`.  
3. **`lockBus` / `unlockBus` existieren**, sind aber **nicht** im External-Dispatch → kein `IOConnectCallMethod`-Selektor.  
4. Die Kette ist **nicht** linear `writeAccess → writeStream → lockBus → transferData`. Real: parallele Access/Stream-Selektoren; Ace verlangt bereits gehaltenes Recursiv-Lock; `transferData` liegt erst unter HPM/`atomic4CC` (I2C) bzw. SPMI (Mac-Host).  
5. Gates: **Admin (`root`)** + Property-Entitlement **`com.apple.private.AppleUVDMUserClient.access`** + Provider **`AppleUVDMEndpoint`** + `isOpen`/`isInactive` + Größenmasks (`len&0xff`, `offset&0xffff`).

---

## 1. `externalMethod()` (BELEGT)

```
AppleUVDMUserClient::externalMethod(uint selector, IOExternalMethodArgumentsOpaque* args)
  x3 = &dispatchArray          // __ZZN…E13dispatchArray @ 0xfffffe0008226d88
  w4 = 7                       // Eintragsanzahl
  x5 = this
  x6 = nullptr
  → IOUserClient2022::dispatchExternalMethod(selector, args, dispatchArray, 7, this, nullptr)
```

### Dispatch-Array-Format (40 Byte / Eintrag)

| Off | Feld |
|-----|------|
| +0x00 | Handler* (PAC; Low32 ⊕ `0x0900c000` → VA) |
| +0x08 | `checkScalarInputCount` |
| +0x10 | `checkStructureInputSize` |
| +0x18 | `checkScalarOutputCount` |
| +0x20 | `checkStructureOutputSize` |

PAC-Decode der Handler-Zeiger: **XOR `0x0900c000`** auf Low-32 (AppleUVDM-Heuristik, BELEGT).

---

## 2. Selector-Zuordnung 0–6 (vollständig, BELEGT)

| Sel | Handler | VA (unslid) | scalarIn | structIn | scalarOut | structOut |
|----:|---------|-------------|----------|----------|-----------|-----------|
| **0** | `_open` | `…a84a850` | 0 | 0 | 0 | 0 |
| **1** | `_close` | `…a84a9c8` | 0 | 0 | 0 | 0 |
| **2** | `readAccess` | `…a84ab44` | **3** | **2** | 0 | 0 |
| **3** | `readStream` | `…a84aea4` | **4** | **2** | 0 | 0 |
| **4** | `writeAccess` | `…a84b454` | **3** | **1** | 0 | 0 |
| **5** | `writeStream` | `…a84b788` | **3** | **1** | 0 | 0 |
| **6** | `getTransportParameters` | `…a84baf8` | 0 | **`0x400000000`** | 0 | 0 |

`0x400000000` = IOUserClient2022-Encoding für **variable Structure-Input** (nicht rohe Bytezahl).

### Nicht im Dispatch (existieren als Methoden)

| Methode | Rolle |
|---------|--------|
| `lockBus(OSObject*, void*, IOExternalMethodArguments*)` | UC-Wrapper → Endpoint `+0x8a8` |
| `unlockBus(…)` | UC-Wrapper → Endpoint `+0x8b0` |

→ Mit den **7** External-Selektoren **nicht** erreichbar. Ace-`writeAccess` prüft dennoch `IORecursiveLockHaveLock` → Lock muss anderweitig gehalten werden (privater Client/CFPlugIn/andere UC-Generation) oder Aufruf scheitert mit Lock-Fehler.

---

## 3. Pro Selector: Name, Parameter, Return, interne Calls

Gemeinsames UC-Muster (Sel 2–5, lock/unlock):

1. `safeMetaCast(target, AppleUVDMUserClient::gMetaClass)`  
2. `isInactive()` → Fail  
3. UC-vtable **`+0x610`**: „is open for this client?“  
4. Structure von `args+0x20` (User-VA-Layout)  
5. `IOMemoryDescriptor::withAddressRange(va, len, options=3, task*)` mit `task` = UC`[+0xe0]`  
6. `prepare` (`IOMD +0x218`) / `readBytes`/`writeBytes` (`+0x208`/`+0x210`)  
7. Call auf Provider **`UC[+0xd8]`** = `AppleUVDMEndpoint*`  
8. Statusbyte → `*(args+0x48)` (scalar output pointer)  
9. `complete` (`+0x220`) / `release` (`+0x28`)

Default-Fehlerbasis oft **`0xe00002bd`** (`kIOReturnNotOpen`-Familie); bei Inactive **`+0x1c`**.

---

### Selector 0 — `_open`

| | |
|--|--|
| **Signatur** | `IOReturn _open(OSObject*, void*, IOExternalMethodArguments*)` |
| **Parameter** | keine Scalars/Structs |
| **Return** | `kIOReturnSuccess` oder **`0xe00002cd`** (`kIOReturnExclusiveAccess`) |
| **Intern** | UC-vtable **`+0x600`** → `AppleUVDMUserClient::open(IOService*, uint, void*)` |

`open`-Checks (BELEGT):

- Fremder Client: `"Attempting to open for a different client"`  
- Inactive: `"Service inactive"`  
- Super/`IOService::open` Fail: `"Could not open user client"`  
- Endpoint exklusiv belegt: `"Endpoint provider open() failed. Already opened…"`

---

### Selector 1 — `_close`

| | |
|--|--|
| **Signatur** | `IOReturn _close(…)` |
| **Parameter** | keine |
| **Return** | Success oder **`0xe00002bc`** |
| **Intern** | UC `close(IOService*, uint)` → Provider-close-Slots (`+0x618` / `+0x610`) |

Fremder Client: `"Attempting to close for a different client"`.

---

### Selector 2 — `readAccess`

| | |
|--|--|
| **Signatur** | `IOReturn readAccess(OSObject*, void*, IOExternalMethodArguments*)` |
| **Structure-Input** (`args+0x20`) | `uint64 userVA`, `uint64 len`, `uint16 field@+0x10` (→ offset-artig, mask `0xffff`) |
| **Dispatch-Counts** | scalarIn=3, structIn=2 (2022-Check; Runtime liest o. g. Layout) |
| **Return** | `IOReturn` (0 = OK); Statusbyte nach Endpoint |
| **Intern** | `withAddressRange` → `prepare` → `IOMallocData(len&0xff)` → **Endpoint `+0x880` `readAccess`** → ggf. `writeBytes` zurück in User-Buffer → `complete`/`release` |

**Endpoint:**

```
AppleUVDMEndpoint::readAccess(uchar* buf, uchar len, uchar* …, ushort offset, uchar* status)
```

Bei Fehler: `IOSleep(10)`-Pfad; Logs: `Not attached` / `Not open` / `Can't create descriptor` / `outBufLen %u` (uvdmlog bit4).

---

### Selector 3 — `readStream`

| | |
|--|--|
| **Signatur** | `IOReturn readStream(…)` |
| **Structure** | mind. zwei User-VA-Ranges (`withAddressRange` ×2) + weitere Felder (`ldp` @+0 / +0x10) |
| **Counts** | scalarIn=4, structIn=2 |
| **Intern** | Endpoint-Stream-Read (Slot analog Access-Familie) |

---

### Selector 4 — `writeAccess`  ★

| | |
|--|--|
| **Signatur** | `IOReturn writeAccess(…)` |
| **Structure-Input** | `userVA` (@0), `len` (@8), `offset` (@0x10) |
| **Counts** | scalarIn=3, structIn=1 |
| **Log** | `"inBufLen %u, offset 0x%X"` (uvdmlog bit4) |
| **Return** | 0 oder Fehlercode; Status → `*(uint64*)(args+0x48)` |
| **Intern** | siehe Ablaufdiagramm unten |

Kern-Call:

```
Endpoint[+0x888] writeAccess(buf, len&0xff, offset&0xffff, &statusByte)
  ≡ AppleUVDMEndpoint::writeAccess(uchar*, uchar, ushort, uchar*)
```

---

### Selector 5 — `writeStream`

| | |
|--|--|
| **Signatur** | `IOReturn writeStream(…)` |
| **Structure** | User-VA + Längen/Flags (zwei `uchar`-Masken an Endpoint) |
| **Intern** | Endpoint **`+0x898`** `writeStream(buf, len, flag, &status)` |

---

### Selector 6 — `getTransportParameters`

| | |
|--|--|
| **Signatur** | `IOReturn getTransportParameters(…)` |
| **Input** | Structure-Out/In über `args+0x58` → `AppleUVDMTransportParameters*` |
| **Inactive** | **`0xe00002d9`** |
| **Intern** | Tail-Call Endpoint **`+0x8a0`** → `getTransportParameters(AppleUVDMTransportParameters*)` → weiter Ace/PD |

---

## 4. Ablauf-Rekonstruktion (korrekt vs. Mission-Skizze)

### 4.1 Was die Mission skizzierte

```
externalMethod → writeAccess → writeStream → lockBus → transferData
```

Das ist **keine** durchgehende Call-Kette im Code.

### 4.2 Tatsächliche Beziehungen (BELEGT)

```mermaid
flowchart TD
  EM[externalMethod sel 0-6]
  EM --> O[_open sel0]
  EM --> C[_close sel1]
  EM --> RA[readAccess sel2]
  EM --> RS[readStream sel3]
  EM --> WA[writeAccess sel4]
  EM --> WS[writeStream sel5]
  EM --> GTP[getTransportParameters sel6]

  LB[lockBus UC-Methode]
  UB[unlockBus UC-Methode]
  LB -. nicht in Dispatch .-> X[kein IOConnect-Selektor]
  UB -. nicht in Dispatch .-> X

  WA --> EPW[Endpoint::writeAccess]
  WS --> EPS[Endpoint::writeStream]
  RA --> EPR[Endpoint::readAccess]
  LB --> EPL[Endpoint::lockBus]
  EPL --> PDL[PDController::lockBus +0x198]

  EPW --> ACEW[Ace::writeAccess]
  ACEW --> CHK{IORecursiveLockHaveLock}
  CHK -->|nein| FAIL[atomic4cc failed or could not lock]
  CHK -->|ja| E4C[Ace vtable +0x1a8 execute4cc]
  E4C --> A4C[AppleHPM::atomic4CC / aUFC]
  A4C --> REGS[HPM writeRegs / readRegs]
  REGS --> I2C[I2C transferData w1=1/2]
  REGS --> SPMI[SPMI register0/extRegister]
```

### 4.3 `writeAccess` UC → Endpoint → Ace → HPM (Detail)

```
AppleUVDMUserClient::writeAccess
  safeMetaCast / isInactive / isOpen(+0x610)
  parse struct: userVA, len, offset
  IOMD::withAddressRange(va, len&0xff, 3, task@UC+0xe0)
  IOMD::prepare(+0x218)
  IOMallocData(len) + IOMD::readBytes(+0x208)   // Kernel-Kopie
  Endpoint* ep = UC[+0xd8]
  ep->vtable[+0x888](buf, len&0xff, offset&0xffff, &status)
      AppleUVDMEndpoint::writeAccess
        obj = EP[+0xb0]   // Ace/Protocol-Seite
        obj->vtable[+0x918](..., buf, len, offset, status)
            AppleUVDMAceInterface::writeAccess(localEP, remoteEP, buf, len, offset, status)
              FourCC word = 'aUFC' (0x43465561)
              baue extData[4] aus offset + (local<<5)|(remote<<2)|1 + type@Ace+0xc
              require IORecursiveLockHaveLock(Ace[+0x10])
              Ace->vtable[+0x1a8] ≈ execute4cc(...)
                → AppleHPM::atomic4CC(...)
                  → writeRegs/readRegs
                    → transferData (I2C/HomePod) ODER SPMI (Mac-Host)
  Statusbyte → args scalarOut
  IOMD complete/release
```

**`writeStream`** ist ein **Geschwister-Selektor** (sel 5), kein Schritt innerhalb von `writeAccess`.

**`lockBus`:** Endpoint leitet an `EP[+0xb0]` Slot **`+0x198`** (`AppleUVDMPDControllerInterface::lockBus(ull)`). Muss **vor** Ace-Access gehalten sein; UC-Selektor dafür fehlt im 7er-Array.

**`transferData`:** nur auf dem **I2C-HPM**-Pfad (`AppleHPMARMI2C`, SoftIIC). Mac-Host-Live nutzt **SPMI** (`register0Write` / `extRegisterWrite`) — gleiche logische 4CC-Ops, anderer Bus.

---

## 5. Prüfungen (Gates & Statuscodes)

### 5.1 Entitlements / Privilegien

| Gate | Ort | Wirkung |
|------|-----|---------|
| `clientHasPrivilege(securityID, "root")` | `initWithTask` | kein Admin → false + Log `"does NOT have admin priviledge!"` |
| `IOUserClientEntitlements` = `com.apple.private.AppleUVDMUserClient.access` | `start` → `setProperty` | IOKit-Open: Live Root → **`0xe00002c1`** NotPrivileged |
| Provider-Cast `AppleUVDMEndpointInterface` | `start` | sonst `"Provider not an AppleUVDMEndpoint"` |

Zusätzlich Default-Locking-Properties: `IOUserClientDefaultLocking`, `…SetProperties`, `…SingleThreadExternalMethod`.

### 5.2 EP-Auswahl / Target

| Check | Ort |
|-------|-----|
| UC nur an **einem** Endpoint (`UC[+0xd8]`) | Open/Start; kein Selector-Parameter „welche EP“ |
| Ace: `localEP` / `remoteEP` in `writeAccess`-Signatur + extData-Bits | Ace `writeAccess` |
| Ace`[+0xc]` ∈ {1,2,3} | sonst `"Unsupported target"` → Fehlerbasis `0xe00002bc+0xb` |
| Live SOP → Ace+0xc=**1** | Prior-Phasen |

### 5.3 Größen / Buffer

| Check | Wert |
|-------|------|
| User-`len` für Access | effektiv **`& 0xff`** (max 255) |
| `offset` | **`& 0xffff`** |
| Register-SPMI-Kontext (Host) | HPM IECS max 64 — unterhalb UC |
| `withAddressRange` Fail | `"Can't create descriptor"` |
| `IOMallocData` Fail | Fehlerpfad ohne Endpoint-Call |

### 5.4 Open / Attach / Lock

| Check | Code / Log |
|-------|------------|
| Inactive | `0xe00002bd+0x1c`, `"Not attached"` |
| Nicht offen | `0xe00002bd+0x10`, `"Not open"` |
| `_open` exklusiv | **`0xe00002cd`** |
| Ace ohne Lock | `"atomic4cc failed or couldn't lock"` |
| UC `lockBus` Fail | **`0xe00002cc`**, `"Cannot lock"` |

### 5.5 Live-Abgleich (Prior)

| Code | Bedeutung | Kontext |
|------|-----------|---------|
| `0xe00002c7` | unsupported | Protocol-Open |
| `0xe00002c2` | badArgument | DataEP open uid=501 |
| `0xe00002c1` | notPrivileged | DataEP open uid=0, kein Entitlement |
| `0xe00002cd` | exclusiveAccess | `_open` |
| `0xe00002be` | noResources | CFPlugIn |

---

## 6. Endpoint-Vtable-Slots (von UC aus, BELEGT)

| Slot | Methode |
|------|---------|
| `+0x880` | `readAccess` |
| `+0x888` | `writeAccess` |
| `+0x898` | `writeStream` |
| `+0x8a0` | `getTransportParameters` |
| `+0x8a8` | `lockBus` |
| `+0x8b0` | `unlockBus` |

UC-Felder: **`+0xd8`** = Endpoint*, **`+0xe0`** = `task*`.

---

## 7. Ace `writeAccess` – extData & FourCC (BELEGT)

```
FourCC @ stack = 0x43465561  // 'aUFC'
extData[0..1] = offset LE
extData[2]    = (localEP<<5) | (remoteEP<<2) | 1
extData[3]    = f(Ace[+0xc], len):
                 type1: len & 0x1f
                 type2: 0x40 | (len & 0x1f)
                 type3: 0x80 | (len & 0x1f)
```

Verbose: `uvdmlog` **bit1** → `"extData: 0x%X"` / local/remote EP-Logs.  
(Auf diesem Mac: Custom-`boot-args` SIP-gesperrt → Default `uvdmlog=1`.)

---

## 8. Gesamtdiagramm Userspace → Wire

```mermaid
sequenceDiagram
  participant App as Userspace Client
  participant UC as AppleUVDMUserClient
  participant EP as AppleUVDMEndpoint
  participant Ace as AppleUVDMAceInterface
  participant HPM as AppleHPM
  participant Bus as I2C transferData / SPMI

  Note over App,UC: Gates: root + Entitlement + Endpoint provider
  App->>UC: IOConnectCallMethod(sel=0) _open
  UC->>EP: open exclusive
  Note over App,UC: lockBus nicht in sel 0-6
  App->>UC: IOConnectCallMethod(sel=4) writeAccess
  UC->>EP: writeAccess(+0x888)
  EP->>Ace: writeAccess(+0x918)
  Ace->>Ace: HaveLock? / extData / aUFC
  Ace->>HPM: execute4cc / atomic4CC
  HPM->>Bus: writeRegs → transferData oder SPMI
  Bus-->>HPM: status
  HPM-->>Ace: IOReturn
  Ace-->>EP: IOReturn + status byte
  EP-->>UC: IOReturn
  UC-->>App: IOReturn + scalar status
```

---

## 9. Policy / Grenzen

- Kein Entitlement-Spoofing, kein AMFI-/SIP-Bypass.  
- Analyse endet am dokumentierten IOKit-Gate (`0xe00002c1`).  
- `transferData` nur Gerät/I2C-Pfad; Mac-Host-Live = SPMI (siehe `spmi_*_phase`).

---

## 10. Artefakt-Index

| Datei | Inhalt |
|-------|--------|
| `uc_symbols.txt` | UC-Symbole |
| `5_open.txt` / `6_close.txt` / `4open.txt` | Open/Close |
| `10readAccess.txt` / `10readStream.txt` | Read-Selektoren |
| `11writeAccess.txt` / `11writeStream.txt` | Write-Selektoren |
| `22getTransportParameters.txt` | Sel 6 |
| `7lockBus.txt` / `9unlockBus.txt` | Nicht-Dispatch |
| `12initWithTask.txt` / `5start.txt` | Gates |
| `EP_*.txt` / `ACE_*.txt` | Endpoint/Ace-Fortsetzung |
| `driver_methods.txt` | Driver-Symbole |

---

## Nächstes (optional)

1. Exact `IOExternalMethodArguments`-Scalar-Belegung Sel 2–5 (welche der „3 Scalars“ live gesetzt werden).  
2. Wie Apple-interne Clients `lockBus` trotz fehlendem Selektor aufrufen (CFPlugIn / andere UC-Klasse).  
3. `execute4cc` → `atomic4CC` Argument-Map 1:1.
