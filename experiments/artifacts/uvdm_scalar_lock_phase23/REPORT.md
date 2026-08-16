# MISSION PHASE 2.3 – Scalar-Layout & lockBus-Mismatch

**Datum:** 2026-08-02  
**Artefakte:** `artifacts/uvdm_scalar_lock_phase23/`  
**Quellen:** HomePod-extrahiert `com.apple.driver.AppleUVDM` / `AppleUVDMDriver` · Live-Mac `AppleUVDMLib.plugin`  
**Bezug:** Phase 2.1 Dispatch · Phase 2.2 Client Hunt

---

## Kurzfazit

1. **Scalar-Belegung Sel 2–5** ist Lib↔UC **1:1 belegt** (User-VA + Längen/Offset bzw. Proto-VA).  
2. **`lockBus`/`unlockBus` (Lib Sel 7)** bleiben außerhalb des UC-Dispatch (0–6) — **ABI-Lücke**.  
3. **Ace `writeAccess` auto-lockt**, wenn `HaveLock` fehlschlägt (`vtable+0x198` mit Arg `1`, danach `+0x1a0` Unlock) → Einzel-`writeAccess` braucht **kein** UC-`lockBus`.  
4. UC-`lockBus` bleibt relevant für **Mehrschritt-Sequenzen** („entire sequence“); über Userspace aktuell **nicht** erreichbar.

---

## 1. `IOExternalMethodArguments` — Scalar-Unpacking (UC, BELEGT)

Gemeinsam: `args+0x20` → Pointer auf Scalar-Array; Outputs über `args+0x48`.

### Selector 4 — `writeAccess`

| Scalar | Lib packt | UC liest | Maske / Nutzung |
|-------:|-----------|----------|-----------------|
| **0** | `vm_allocate`-VA (nach `memmove` User→VM) | `ldp` low | User-VA → `IOMemoryDescriptor::withAddressRange(..., options=3)` |
| **1** | Länge (`unsigned char`) | `ldp` high | `len & 0xff` |
| **2** | Offset (`unsigned short`) | `ldr [+0x10]` | `offset & 0xffff` |

- Dispatch: `scalarIn=3`, `scalarOut=1` (Statusbyte → `*args+0x48`)  
- Lib: `IOConnectCallScalarMethod(sel=4, inputCnt=3, outputCnt=1)`  
- Endpoint: `writeAccess(buf*, len, offset, status*)`

**Lib-Signatur (nm):**  
`writeAccess(void*, unsigned long long /*src*/, unsigned char len, unsigned short offset, unsigned char* status)`

### Selector 2 — `readAccess`

| Scalar | UC liest | Maske / Nutzung |
|-------:|----------|-----------------|
| **0** | VA | Out-Buffer-MD |
| **1** | Länge | `len & 0xff` |
| **2** | Offset | **`ldrh`** von `[+0x10]` → `offset & 0xffff` |

- Dispatch: `scalarIn=3`, `scalarOut=2` (zwei Status-/Fail-Bytes)  
- Lib: analog mit `vm_allocate` + Copy-out nach Erfolg  
- Log: `"outBufLen %u"`

**Lib-Signatur:**  
`readAccess(void*, ull dst, uchar len, uchar*, ushort offset, uchar* status)`

### Selector 5 — `writeStream`

| Scalar | Bedeutung (UC) | Maske |
|-------:|----------------|-------|
| **0** | Payload-VA | — |
| **1** | `inBufLen` | `& 0xff` |
| **2** | `protoLen` | `& 0xff` |

- Log: `"inBufLen %u, protoLen %u"`  
- Lib: `writeStream(void*, ull, ushort, uchar, uchar*)`

### Selector 3 — `readStream`

| Scalar | Bedeutung (UC) | Maske |
|-------:|----------------|-------|
| **0** | Data-VA | — |
| **1** | `outBufLen` | `& 0xff` |
| **2** | Proto-VA | zweites `withAddressRange` |
| **3** | `protoBufLen` | `& 0xffff` |

- Dispatch: `scalarIn=4`, `scalarOut=2`  
- Log: `"outBufLen %u, protoBufLen %u"`

### Selector 6 — `getTransportParameters` (Struct)

| | |
|--|--|
| API | `IOConnectCallStructMethod` |
| Lib | `*outSize = 4` initial |
| Inhalt | siehe `docs/UVDM_TRANSPORT_PARAMETERS.md` (`0x40`, `0x10`, `0x14`) |

### Selector 0 / 1 — open / close

Keine Scalars; Lib `IOConnectCallScalarMethod` mit `inputCnt=0`.

---

## 2. lockBus-Mismatch — Auflösung

### 2.1 Fakten

| Schicht | Verhalten |
|---------|-----------|
| **Lib** | `lockBus` / `unlockBus` → **Selektor 7**; Unterscheidung nur `inputCnt` 1 vs 0 |
| **UC `externalMethod`** | `dispatchExternalMethod(..., count=7)` → gültig nur **0–6** |
| **UC-Methoden** | `lockBus`/`unlockBus` **existieren** (lesen Scalar0 als `ull`, rufen Endpoint `+0x8a8` / `+0x8b0`) — **nicht** im Array |
| **Endpoint** | `lockBus(y)` → Provider `[+0xb0]` VTable **`+0x198`**; `unlockBus` → **`+0x1a0`** |
| **PDController** | Eigenes `lockBus`: Deadline aus Timeout-Param, `IORecursiveLockTryLock`, SOP-x-Retries |

### 2.2 Ace `writeAccess` — Auto-Lock (BELEGT, neu)

```
HaveLock(Ace[+0x10]) ?
  ja  → execute4cc (+0x1a8)          // Lock bleibt beim Caller
  nein→ lockBus-Slot (+0x198, arg=1)
          → bei Erfolg execute4cc
          → unlockBus-Slot (+0x1a0)
          → Return
```

PAC-Diversifier der Slots matchen Endpoint-`lockBus`/`unlockBus` (`0xe377` / `0x9c64`) — **gleiche VTable-Slots**.

**Konsequenz:** Ein einzelner Userspace-`writeAccess` (nach erfolgreichem Open) kann den Bus **ohne UC-Selektor 7** sperren.  
UC-`lockBus` ist für **gehaltene** Multi-Op-Sequenzen gedacht (Strings: `"Failed to lock for the entire sequence"`, `"Cannot lock"`).

### 2.3 Warum Lib trotzdem Sel 7 sendet

| Hypothese | Status |
|-----------|--------|
| Ältere UC-Generation mit 8 Dispatch-Einträgen | **STARKE INFERENZ** (Handler existieren, Array zu kurz) |
| Mac-Host-KC weicht von HomePod-KC ab | Mac `System`/`Boot` KC: **kein** extractbares `com.apple.driver.AppleUVDM` Fileset-Entry; Live-Kext ist „shallow“ (nur PlugIn) — Host-UC-Binary hier **nicht** 1:1 vergleichbar |
| Dead / Legacy-API in Lib | Möglich; Einzel-Write-Pfad über Ace-Auto-Lock trotzdem nutzbar |

### 2.4 In-Kernel-Pfade (ohne UC)

- `AppleUVDMPDControllerInterface::lockBus` — SOP/HPM-Lock-Retry  
- LightningAdapter (Protocol ID 9) — direkter Endpoint-Zugriff  
- Ace-interne Auto-Lock in Access/Stream-Pfaden

---

## 3. Rekonstruierte Legitimate-Sequenz (aktualisiert)

```
IOServiceOpen / CFPlugIn start
    → openEndpoint          sel 0
    → getTransportParameters sel 6   (optional, read-only)
    → [optional] lockBus    sel 7    ⚠ UC-Dispatch: tot auf analysiertem KC
    → writeAccess / readAccess / Streams   sel 4/2/5/3
         Ace: Auto-Lock falls nötig
    → [optional] unlockBus  sel 7    ⚠ tot
    → closeEndpoint         sel 1
```

Für **eine** Access-Op: `open → writeAccess` reicht modellseitig (Ace sperrt selbst).  
Für **Sequenz** ohne Zwischen-Unlock: UC-`lockBus` wäre nötig — derzeit Userspace-seitig **gebrochen**.

---

## 4. Lib ↔ Kernel Parameter-Map (Kurz)

| Lib-API | Sel | Scalars (Userspace → Kernel) |
|---------|----:|------------------------------|
| `openEndpoint` | 0 | — |
| `closeEndpoint` | 1 | — |
| `readAccess` | 2 | VA, len8, offset16 |
| `readStream` | 3 | dataVA, outLen8, protoVA, protoLen16 |
| `writeAccess` | 4 | VA, len8, offset16 |
| `writeStream` | 5 | VA, inLen8, protoLen8 |
| `getTransportParameters` | 6 | Struct out (4 B) |
| `lockBus` | 7 | timeout/key `ull` | **nicht dispatchbar** |
| `unlockBus` | 7 | — | **nicht dispatchbar** |

---

## 5. Policy / Grenzen

- Keine Live-Calls / kein Entitlement-Bypass.  
- Scalar-Map rein aus Disasm (Lib + UC).  
- Mac-Host-UC-Binary nicht aus KC extractbar → Vergleich Host vs HomePod-Dispatch-Count **offen**.

---

## 6. Artefaktindex

| Datei | Inhalt |
|-------|--------|
| `ace_writeAccess_lockpath.txt` | HaveLock / Auto-Lock / Unlock |
| `ace_haveLock_gate.txt` / `ace_nolock_fail.txt` | Gate-Ausschnitte |
| `pd_lockBus.txt` | PDController Lock-Retry |
| `uc_externalMethod.txt` | count=7 |
| `driver_lock_strings.txt` | Lock-bezogene Kernel-Strings |

Prior: `artifacts/uvdm_dispatch_phase21/11writeAccess.txt`, `10readAccess.txt`, `10readStream.txt`, `7lockBus.txt` · Lib: `artifacts/uvdm_client_hunt_phase22/lib_*.txt`

---

## Fazit

Phase 2.3 schließt die offene Frage aus 2.1/2.2: **Scalar-Layouts sind klar**; **Selektor 7 ist tot im External-Dispatch**, aber **Ace kompensiert** fehlendes UC-`lockBus` für Einzel-Access/Stream durch Auto-Lock. Der verbleibende Engpass für Research bleibt unverändert das **Open-Gate** (Admin + Entitlement) — nicht die Scalar-Packung.
