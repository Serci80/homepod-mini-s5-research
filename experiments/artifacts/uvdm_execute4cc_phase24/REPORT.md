# MISSION PHASE 2.4 – execute4cc → atomic4CC Argument-Map

**Datum:** 2026-08-02  
**Artefakte:** `artifacts/uvdm_execute4cc_phase24/`  
**Binaries:** `AppleUVDMDriver` (Ace), `AppleHPM` (atomic4CC)  
**Bezug:** Phase 2.1–2.3 · `artifacts/atomic4cc_hal_phase/` · `artifacts/ace_wire_phase/`

---

## Kurzfazit

1. **`Ace::execute4cc` und `AppleHPM::atomic4CC` haben dieselbe C++-Signatur** (11 Parameter nach `this`) — **1:1 Parameter-ABI**.  
2. Ace ruft **`atomic4CC` nicht per Symbol** auf; es **reimplementiert** dieselbe 4CC-Engine und spricht HPMARM **`+0x8c0` (Write)** / **`+0x8d0` (Read/Poll)** direkt an.  
3. `AppleHPMInterface::execute4Cc` → VTable **`+0x9a8` = `atomic4CC`** (paralleler Einstieg).  
4. `writeAccess` → `execute4cc`: FourCC **`aUFC`**, width **1**, Payload + 4-Byte **extData**, Timeout **1 s**.

---

## 1. Identische Signatur (BELEGT nm)

```text
Ace::execute4cc(
  unsigned char,                          // P1  width
  unsigned char*,                         // P2  fourCC (4 B)
  unsigned char*,                         // P3  inBuf
  unsigned char*,                         // P4  extData in (4 B)
  unsigned char*,                         // P5  outBuf
  unsigned char*,                         // P6  outExtData (4 B)
  unsigned short,                         // P7  inLen
  unsigned short,                         // P8  outLen
  unsigned long long,                     // P9  timeoutSec (Ace: clock interval)
  unsigned long long,                     // P10 HPM-Helper arg (oft 0)
  unsigned int)                           // P11 flags (oft 0)

AppleHPM::atomic4CC( … gleiche Typen … )
```

Zusätzlich: `AppleHPM::hpmAtomic4CC` — gleiche Semantik mit `IOMemoryDescriptor*` statt `uchar*`.

---

## 2. Call-Graph (korrigiert)

```
UC writeAccess / readAccess
  → Endpoint → Ace::writeAccess / readAccess
       pack Magic aUFC + extData[4]
       → Ace vtable +0x1a8 = execute4cc
            → [Ace+0x18] AppleHPMARM*
                 +0x8d0  Read/Poll  (Disc 0x4d5e)
                 +0x8c0  Write      (Disc 0xe3a3)
            (Log-String sagt „atomic4cc failed…“, Call ist execute4cc)

Separater Einstieg:
AppleHPMInterface::execute4Cc(ushort, uchar*, uchar*, uchar)
  → AppleHPM +0x9a8 = atomic4CC
       → get4ccLockStatus (+0x9c0) / set4ccLock (+0x9c8)
       → gleiche +0x8c0 / +0x8d0 Register-Engine
```

**Korrektur zu älteren Docs:** Access-Pfad ist `execute4cc` ⇢ HPM-Helpers, nicht ein direkter Symbol-Call `atomic4CC`. ABI und Register-Sequenz sind dennoch **deckungsgleich**.

---

## 3. writeAccess → execute4cc (BELEGT Packing)

### 3.1 Register / Stack beim Call

| ABI-Slot | writeAccess setzt | Bedeutung |
|----------|-------------------|-----------|
| w1 | `#1` | **width = 1** (8-bit Engine) |
| x2 | `&sp+0x3c` | FourCC **`aUFC`** (`u32 LE 0x43465561`) |
| x3 | inBuf | Payload |
| x4 | `&sp+0x34` | **extData** in (4 B, s. §3.2) |
| x5 | `NULL` | outBuf (Write: leer) |
| x6 | `&sp+0x38` | **outExtData** (4 B out) |
| x7 / P7 | inBufLen | Länge Payload |
| Stack P8 | `strh 0` | outLen = 0 |
| Stack P9 | `ull 1` | **Timeout = 1** → `clock_interval_to_absolutetime_interval` |
| Stack P10 | `0` | an HPM-Helper als x1 |
| Stack P11 | `0` | an HPM-Helper als x5 (flags) |

### 3.2 extData-Layout (Access, BELEGT)

| Off | Inhalt |
|----:|--------|
| 0–1 | `offset` u16 LE |
| 2 | `(localEP<<5) \| (remoteEP<<2) \| …` |
| 3 | Längen-/Target-Nibble (`len&0x1f` / `0x40|` / `0x80|` je `Ace[+0xc]` SOP-Target) |

Magic liegt **separat** in P2 (`aUFC`), nicht in extData.

### 3.3 outExtData-Response (kurz)

| Feld | Bedeutung |
|------|-----------|
| Byte+2 (`ldrsb`) | Status; MSB → Fehler |
| Bits[2:6] | optional failCode |
| Byte+3 `&0x1f` | returnLen |

---

## 4. execute4cc / atomic4CC — Parameter → Engine (1:1)

| Param | execute4cc Nutzung | atomic4CC Nutzung |
|------:|--------------------|-------------------|
| **width** | `1` → Side **`0x13`**, Cmd **`0x63`**, byteWidth **8**; `2` → **`0x12`/`0x67`/16** | **identisch** |
| **fourCC** | (Ace schreibt Engine direkt; FourCC schon von Caller) | `strncmp` `aUFC`/`sUFC`/`mUFC`/`pUFC` |
| **inBuf / inLen** | Chunk-Loop ≤`0x40`, max **`0x104`** | gleich |
| **extData** | zuerst Write 4 B an Side-Reg | gleich (Side-Reg zuerst) |
| **outBuf / outLen** | Read/Poll über `+0x8d0` | gleich |
| **outExtData** | Status nach Abschluss | gleich |
| **timeout** | Absolutzeit-Deadline | gleich (Ace: Intervall aus P9) |
| **P10 / P11** | → HPM `+0x8c0/+0x8d0` als x1 / x5 | intern analog |

### Width → Register (beide, BELEGT)

| width | Side-Reg (4 B) | Engine-Regs (Chunks) | Cmd-Byte |
|------:|----------------|----------------------|----------|
| **1** | `0x13` | `0x09, 0x60, 0x61, 0x62` | `0x63` |
| **2** | `0x12` | `0x11, 0x64, 0x65, 0x66` | `0x67` |

### Sequenz in execute4cc (BELEGT)

1. Größen-Check `inLen`/`outLen` ≤ `0x104`  
2. Width → Side-Reg + Reg-Pool + Cmd-Byte  
3. Optional/`!CMD`-Pfad: Read `+0x8d0`, vergleich `!CMD` / zero / `ABRT`  
4. Bei Bedarf Write 4 B **extData** an Side-Reg (`+0x8c0`, len=4)  
5. Payload-Loop: bis 5 Chunks × ≤`0x40` an Engine-Regs (`+0x8c0`)  
6. Poll/Read Antwort (`+0x8d0`), Timeout-Sleep 5 ms  

`atomic4CC` zusätzlich: `closeGate`, FourCC-Switch, `get4ccLockStatus` / `set4ccLock`.

---

## 5. HPM-Helper `+0x8c0` / `+0x8d0` Call-Konvention (aus Ace)

| Arg | Rolle (STARKE INFERENZ aus Callsites) |
|-----|----------------------------------------|
| x0 | `AppleHPMARM*` (`Ace[+0x18]`) |
| x1 | P10 (Access: oft **0**) |
| x2 | **Registeradresse** (Side oder Engine-Byte) |
| x3 | Buffer* |
| x4 | Länge (`4`, `0x40`, …) |
| x5 | P11 flags (Access: oft **0**) |

Write-Disc `0xe3a3`, Read-Disc `0x4d5e` — gleich in Ace und `atomic4CC` (HAL-Phase).

---

## 6. FourCC-Tabelle

| FourCC | LE | Ace-Caller | HPM `atomic4CC` |
|--------|-----|------------|-----------------|
| **aUFC** | `0x43465561` | read/write/reset **Access** | ja |
| **sUFC** | `0x43465573` | read/write **Stream** | ja |
| **mUFC** | `0x4346556d` | `setUVDMMode` | ja |
| **pUFC** | — | — | ja (Ace-Caller hier nicht vertieft) |

---

## 7. End-to-End Access-Write (kompakt)

```
writeAccess(localEP, remoteEP, buf, len, offset, status*)
  extData = pack(offset, EPs, len, SOP-target)
  execute4cc(width=1, "aUFC", buf, extData, NULL, outExt, len, 0, timeout=1, 0, 0)
    HPMARM writeRegs(side=0x13, extData, 4)
    HPMARM writeRegs(0x09/0x60/…, payload chunks ≤0x40)
    HPMARM read/poll → outExt / status
```

Bus darunter: I2C `transferData` (Gerät) bzw. SPMI (Mac-Host) — siehe `transferdata_phase` / `spmi_*_phase`.

---

## 8. Policy

Nur statische Rekonstruktion. Keine Live-4CC-Writes.

---

## 9. Artefaktindex

| Datei | Inhalt |
|-------|--------|
| `ace_execute4cc_full.txt` / `_cont.txt` | Ace-Engine inkl. Chunk-Loop |
| `ace_writeAccess_full.txt` | Packing → `+0x1a8` |
| `hpm_atomic4CC_full.txt` | HPM-Parallelimplementierung |
| `hpm_iface_execute4Cc.txt` | Interface → `+0x9a8` |
| `driver_4cc_syms.txt` / `hpm_4cc_syms.txt` | Symbole |
| `*_4cc_strings.txt` | Log-/FourCC-Strings |

---

## Fazit

Die Argument-Map **Ace `execute4cc` ↔ HPM `atomic4CC`** ist **1:1 auf Signatur- und Register-Engine-Ebene**. Der UVDM-Access-Pfad nutzt die Ace-Kopie der Engine (direkt `+0x8c0/+0x8d0`); `atomic4CC` ist der HPM-seitige Zwilling hinter `execute4Cc`. Offen für Folgearbeit: genaue Semantik von Helper-Args **P10/P11** wenn ≠0, und Stream/`sUFC`-Packing analog zu Access.
