# UVDM VTable Map — AppleUVDMLib

**Quelle:** `otool -s __DATA __data` + `nm` + Disasm `artifacts/uvdm_source_dumps/UVDM_LIB_RE/08_disassembly.txt`  
**Binary:** `/System/Library/Extensions/AppleUVDM.kext/Contents/PlugIns/AppleUVDMLib.plugin/Contents/MacOS/AppleUVDMLib`  
**Arch:** arm64e · LC_UUID `<UUID>`

Layout folgt dem Apple-IOCFPlugIn-Muster: `_reserved`, dann IUnknown, dann `version`/`revision`, dann Methoden.

---

## 1. `AppleUVDMLibPriv::sIOCFPlugInVTable` @ `0x8000` — BELEGT

| Slot | Offset | Symbol / Wert | Adresse | Status |
|------|--------|---------------|---------|--------|
| `_reserved` | +0x00 | NULL | — | BELEGT (qword 0) |
| `QueryInterface` | +0x08 | `queryInterfaceStatic` | `0x6f8` | BELEGT |
| `AddRef` | +0x10 | `addRefStatic` | `0x874` | BELEGT |
| `Release` | +0x18 | `releaseStatic` | `0x888` | BELEGT |
| `version` | +0x20 | `1` | — | BELEGT |
| `revision` | +0x22 / packed | `0` | — | BELEGT (qword `1,0`) |
| `Probe` | +0x28 | `probeStatic` | `0x8e8` | BELEGT |
| `Start` | +0x30 | `startStatic` | `0x928` | BELEGT |
| `Stop` | +0x38 | `stopStatic` | `0x97c` | BELEGT |

### Signaturen (aus demangled nm — BELEGT)

```text
queryInterfaceStatic(void*, CFUUIDBytes, void**)
addRefStatic(void*)
releaseStatic(void*)
probeStatic(void*, __CFDictionary const*, unsigned int, int*)
startStatic(void*, __CFDictionary const*, unsigned int)
stopStatic(void*)
```

Parameterbedeutung Probe/Start (`unsigned int` = `io_service_t`): **STARKE INFERENZ** (IOCFPlugIn-Konvention + Nutzung als `IOObjectConformsTo` / `IOServiceOpen`-Target).

---

## 2. `AppleUVDMLibPriv::sAppleUVDMLibVTable` @ `0x8040` — BELEGT

| Slot | Offset | Symbol | Adresse | Status |
|------|--------|--------|---------|--------|
| `_reserved` | +0x00 | NULL | — | BELEGT |
| `QueryInterface` | +0x08 | `queryInterfaceStatic` | `0x6f8` | BELEGT (geteilt) |
| `AddRef` | +0x10 | `addRefStatic` | `0x874` | BELEGT |
| `Release` | +0x18 | `releaseStatic` | `0x888` | BELEGT |
| `version` | +0x20 | `1` | — | BELEGT |
| `revision` | — | `0` | — | BELEGT |
| `openEndpoint` | +0x28 | `openEndpoint` | `0x9b0` | BELEGT |
| `closeEndpoint` | +0x30 | `closeEndpoint` | `0xa00` | BELEGT |
| `readAccess` | +0x38 | `readAccess` | `0xa50` | BELEGT |
| `writeAccess` | +0x40 | `writeAccess` | `0xbec` | BELEGT |
| `readStream` | +0x48 | `readStream` | `0xd84` | BELEGT |
| `writeStream` | +0x50 | `writeStream` | `0xf9c` | BELEGT |
| `getTransportParameters` | +0x58 | `getTransportParameters` | `0x1134` | BELEGT |
| `lockBus` | +0x60 | `lockBus` | `0x118c` | BELEGT |
| `unlockBus` | +0x68 | `unlockBus` | `0x11dc` | BELEGT |

### Methodensignaturen (nm demangled — BELEGT; Semantik der Parameter nur soweit Namen/Typen)

```text
openEndpoint(void*)
closeEndpoint(void*)
readAccess(void*, unsigned long long, unsigned char, unsigned char*, unsigned short, unsigned char*)
writeAccess(void*, unsigned long long, unsigned char, unsigned short, unsigned char*)
readStream(void*, unsigned long long, unsigned short, unsigned short*, unsigned char*, unsigned long long, unsigned char)
writeStream(void*, unsigned long long, unsigned short, unsigned char, unsigned char*)
getTransportParameters(void*, AppleUVDMTransportParameters*)
lockBus(void*, unsigned long long)
unlockBus(void*)
```

**UNBEKANNT / nicht erfinden:** Feldlayout von `AppleUVDMTransportParameters` (nur Größeshinweis: Struct-Call initialisiert Output-Size auf **4** Bytes — siehe Selector-Map). Bedeutungen von Offset-/Length-/Flags-Parametern über die C++-Typen hinaus.

---

## 3. QueryInterface — UUID-Zweige — BELEGT

Disasm `queryInterfaceStatic` @ `0x6f8`:

| UUID | Ergebnis | Status |
|------|----------|--------|
| `00000000-0000-0000-C000-000000000046` (IUnknown) | Interface @ object+0x8 (IOCFPlugIn-Seite) | BELEGT |
| `<UUID>` (`kIOCFPlugInInterfaceID`) | dasselbe | BELEGT |
| `<UUID>` (AppleUVDMLib) | Interface @ object+0x18 | BELEGT |
| sonst | `0x80000004` (`E_NOINTERFACE`) | BELEGT (`movk w21, #0x8000`) |

---

## 4. Probe / Start / Stop — Verhalten — BELEGT

| Methode | Verhalten | Return |
|---------|-----------|--------|
| `probeStatic` | `IOObjectConformsTo(service, "AppleUVDMEndpoint")` | `0` ok; sonst `0xe00002c2` (`kIOReturnBadArgument`) |
| `startStatic` | speichert service; `IOServiceOpen(service, mach_task_self(), type=0, &conn@+0x38)` | IOReturn; wenn conn==0 → `0xe00002c0` |
| `stopStatic` | `IOServiceClose` wenn conn≠0 | `0` |

String `"AppleUVDMEndpoint"` @ cstring `0x15f8` — BELEGT.

---

## 5. C++-Objekt `AppleUVDMLibPriv` (teilweise)

| Offset | Inhalt | Status |
|--------|--------|--------|
| +0x00 | C++ vtable (PAC) | BELEGT ctor |
| +0x08 | Ptr → `sIOCFPlugInVTable` | BELEGT |
| +0x10 | self / related | STARKE INFERENZ |
| +0x18 | Ptr → `sAppleUVDMLibVTable` | BELEGT |
| +0x20 | self | BELEGT (`str x0,[x0,#0x20]`) |
| +0x28 | Factory CFUUIDRef | BELEGT |
| +0x30 | refcount (`uint32`) | BELEGT |
| +0x34 | gespeicherte `io_service_t` | BELEGT startStatic |
| +0x38 | `io_connect_t` | BELEGT start/stop/methods |

Allokationsgröße: `0x40` Bytes — BELEGT `alloc` @ `0x12d4`.
