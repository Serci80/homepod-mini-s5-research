# UVDM Selector Map — statisch (AppleUVDMLib → AppleUVDMUserClient)

**Regel:** nur aus Lib-Disassembly; **keine** Calls, kein Fuzzing, kein Bruteforce.  
**Quelle:** `artifacts/uvdm_source_dumps/UVDM_LIB_RE/08_disassembly.txt` + demangled nm.

IOKit-API:

```text
IOConnectCallScalarMethod(conn, selector, input, inputCnt, output, outputCnt)
IOConnectCallStructMethod(conn, selector, inStruct, inSize, outStruct, outSize)
```

`conn` liegt in `AppleUVDMLibPriv` @ `+0x38` (nach `startStatic`).

---

## Scalar-Selectoren — BELEGT

| Sel | Lib-Methode | inputCnt | outputCnt | Anmerkungen | RO/W |
|-----|-------------|----------|-----------|-------------|------|
| **0** | `openEndpoint` @ `0x9b0` | 0 | 0* | `mov w1,#0`; output-Count-Ptr auf Stack-Null; Return bool (`cset eq`) | open / State |
| **1** | `closeEndpoint` @ `0xa00` | 0 | 0* | `mov w1,#1` | close / State |
| **2** | `readAccess` @ `0xa50` | **3** | **2** | Inputs: vm-addr, length, offset/flags-scalar; Outputs: 2 Scalars (Status-Bytes) | **read** |
| **3** | `readStream` @ `0xd84` | **4** | **2** | Zwei `vm_allocate`-Puffer (data + proto); Inputs packed @ `-0x78` | **read** |
| **4** | `writeAccess` @ `0xbec` | **3** | **1** | memmove User→vm; dann Scalar | **write** |
| **5** | `writeStream` @ `0xf9c` | **3** | **1** | analog writeAccess | **write** |
| **7** | `lockBus` @ `0x118c` | **1** | 0 | Input: `unsigned long long` Timeout/Key? (Param `y`) | lock |
| **7** | `unlockBus` @ `0x11dc` | **0** | 0 | **gleicher Selector**, andere inputCnt | unlock |

\* outputCnt-Pointer wird übergeben, initial 0 — BELEGT; Kernel kann Count ändern (**UNBEKANNT** ob Outputs genutzt).

### `readAccess` Input-Packing — BELEGT aus Disasm

Vor Call (`sel=2`, `inputCnt=3`, `outputCnt=2`):

- Scalar0: `vm_allocate`-Adresse  
- Scalar1: Länge (`unsigned char` width → erweitert)  
- Scalar2: Offset/Flag aus `unsigned short`-Param  

Nach Erfolg: `memmove` von VM-Puffer → Caller-Buffer, wenn Output-Flags ok.

Genaues Kernel-Feldlayout der Scalars: **UNBEKANNT** über Lib-Sicht hinaus.

### `readStream` — BELEGT

- `sel=3`, `inputCnt=4`, `outputCnt=2`  
- Zwei VM-Regionen (Payload + Protocol-Buffer)  
- Kernel-Strings: `outBufLen %u, protoBufLen %u` (KC strings)

### `writeAccess` / `writeStream` — BELEGT

- `sel=4` / `sel=5`  
- Kernel-Strings: `inBufLen %u, offset 0x%X` / `inBufLen %u, protoLen %u`

### `lockBus` / `unlockBus` — BELEGT

- Beide **Selector 7**  
- Unterscheidung nur über `inputCnt` (1 vs 0)  
- Kernel-Strings: `lockBus` / `Cannot lock` / `unlockBus`

---

## Struct-Selectoren — BELEGT

| Sel | Lib-Methode | inSize | outSize (initial) | RO/W |
|-----|-------------|--------|-------------------|------|
| **6** | `getTransportParameters` @ `0x1134` | 0 (`inStruct=NULL`) | **4** (`str x9,[sp,#8]` mit `w9=#4`) | **read-only** |

- Bei `params==NULL`: Return `0xe00002c2` — BELEGT  
- Typname: `AppleUVDMTransportParameters` — BELEGT Symbol  
- **Feldlayout UNBEKANNT**; nur Mindest-/Initialgröße 4 Bytes aus Userspace-Seite belegt. Kernel kann `*outSize` anpassen (**UNBEKANNT** finales Size).

---

## Größenprüfungen — STARKE INFERENZ / Kernel-Strings

Userspace-Lib:

- Allokationen über `vm_allocate` mit Caller-Längen  
- Fehlerpfade mit `0xe00002bc` (`kIOReturnNoMemory`-Familie) / `+2` Varianten — BELEGT immediates  

Kernel-Strings (ohne Disasm der Checks):

```text
outBufLen %u
inBufLen %u, offset 0x%X
inBufLen %u, protoLen %u
outBufLen %u, protoBufLen %u
Can't create descriptor
failCode 0x%X
```

Exakte Maxima: **UNBEKANNT** (nicht aus Lib ableitbar). HPM-IECS-Nebenkanal nennt max 64 für Register — **andere** Klasse (`AppleHPMARMSPMI`), nicht UVDM-UserClient.

---

## Read-only vs Write — Übersicht

| Methode | Klassifikation | Erster kontrollierter Test? |
|---------|----------------|------------------------------|
| `getTransportParameters` | read-only Metadaten | **ja — Preferent** (kein Geräte-Write) |
| `readAccess` / `readStream` | read Device/EP | ja, nach Open+openEndpoint; invasiver |
| `openEndpoint` / `closeEndpoint` | State | nötig vor I/O |
| `lockBus` / `unlockBus` | Bus-Exklusivität | Seiteneffekte möglich |
| `writeAccess` / `writeStream` | **write** | nicht als Ersttest |

**Wichtig:** Ohne Entitlement scheitert bereits `IOServiceOpen`/`Start` mit `0xe00002c1` — kein Selector erreichbar.

---

## Mapping-Vollständigkeit

Selectoren **0–7** sind aus der Lib vollständig belegt. Weitere Kernel-Selectoren ohne Lib-Wrapper: **UNBEKANNT** (nicht gesucht/gefuzzed).
