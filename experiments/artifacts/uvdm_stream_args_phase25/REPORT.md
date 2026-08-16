# MISSION PHASE 2.5 – Stream/`sUFC`-Packing & P10/P11

**Datum:** 2026-08-02  
**Artefakte:** `artifacts/uvdm_stream_args_phase25/`  
**Bezug:** Phase 2.4 (`execute4cc`/`atomic4CC`) · `ace_wire_phase`

---

## Kurzfazit

1. **Stream** nutzt FourCC **`sUFC`**, width **1**, Timeout **1**, P10/P11 **0** — gleiches `execute4cc`-Gerüst wie Access.  
2. **extData** unterscheidet sich klar: Stream hat **kein Offset-Feld**; dafür Längen-/Proto-Bytes und optional Read-Bit.  
3. **P10/P11** werden 1:1 als **x1/x5** an HPMARM `+0x8c0`/`+0x8d0` durchgereicht; **alle Ace-Caller setzen 0**. Semantik ≠0: nur aus Helper-Signatur erschließbar (Context/Mode), kein Ace-Beleg.

---

## 1. Access vs Stream vs Mode (Vergleich)

| | **Access `aUFC`** | **Stream `sUFC`** | **Mode `mUFC`** |
|--|-------------------|-------------------|-----------------|
| Magic LE | `0x43465561` | `0x43465573` | `0x4346556d` |
| width | 1 | 1 | 1 |
| inBuf | Payload | Payload | `NULL` |
| inLen | len | `inBufLen` | 0 |
| outBuf | Read: ja / Write: `NULL` | Read: Data+Proto / Write: `NULL` | `NULL` |
| outLen (P8) | 0 (Write) | Write: 0 / Read: `outBufLen` | 0 |
| Timeout P9 | 1 | 1 | 1 |
| P10 / P11 | 0 / 0 | 0 / 0 | 0 / 0 |
| Max len | (Access-Nibble) | **`inBufLen`/`outBufLen` < `0x41`** sonst TransportParameters-Fehler | — |
| Lock | HaveLock / Auto `+0x198` | gleich | kein HaveLock-Gate vor Call* |

\* `setUVDMMode` ruft `execute4cc` direkt ohne vorheriges `HaveLock` (Ace kann intern trotzdem locken).

---

## 2. Stream extData-Layout (BELEGT)

### 2.1 `writeStream` → extData (P4), 4 Bytes

Signatur:  
`writeStream(localEP, remoteEP, buf*, inBufLen, protoLen, status*)`

| Off | Inhalt | Quelle |
|----:|--------|--------|
| 0 | `0` | fest |
| 1 | Target-/Len-Nibble | `Ace[+0xc]`: Typ1 `protoLen&0x1f`; Typ2 `0x40\|…`; Typ3 `0x80\|…` |
| 2 | `(localEP<<5) \| (remoteEP<<2)` | **ohne** Read-Bit |
| 3 | `inBufLen - protoLen` | Payload ohne Proto-Vorspann |

Zusätzlich: Check `inBufLen >= 0x41` → Fail + Log *Message length exceeds maximum… See getTransportParameters.*

`execute4cc`-Call (Write):

| Slot | Wert |
|------|------|
| P2 | `&sUFC` |
| P3 | `buf` |
| P4 | `&extData` |
| P5 | `NULL` |
| P6 | `&outExtData` |
| P7 | `inBufLen` |
| P8 | 0 |

### 2.2 `readStream` → extData (P4)

| Off | Inhalt |
|----:|--------|
| 0 | `0` |
| 1 | Target-Nibble (aus `protoLen`-Param / SOP-Target) |
| 2 | `(localEP<<5) \| (remoteEP<<2) \| **1**` | **Read-Bit gesetzt** |
| 3 | `outBufLen` |

| Slot | Wert |
|------|------|
| P3 | Proto-/Nebenpuffer (7. Param der Ace-API) |
| P5 | Data-Out-Buffer |
| P7 | zugehörige Nebenlänge |
| P8 | `outBufLen` (Stack `strh`) |

### 2.3 Access extData (Erinnerung, Kontrast)

| Off | Access |
|----:|--------|
| 0–1 | **offset** u16 LE |
| 2 | EP-Packing (+ Richtungs-/Flags) |
| 3 | Len-/Target-Nibble |

→ Stream ersetzt Offset durch Längenarithmetik / Proto-Split.

---

## 3. `resetAccess` / `setUVDMMode` (kurz)

| API | FourCC | extData-Kern |
|-----|--------|--------------|
| `resetAccess` | `aUFC` | EP-Packing mit `\|2` (Reset-Flag), Len-Nibble 0 |
| `setUVDMMode(bool)` | `mUFC` | Byte0 = enable-Bool; Target-Nibble; inBuf/inLen = 0 |

Stack P9–P11 weiterhin `timeout=1`, `P10=0`, `P11=0`.

---

## 4. P10 / P11 — Semantik

### 4.1 Durchreichung (BELEGT)

```
execute4cc / atomic4CC:
  P10 → x21 → HPMARM +0x8c0/+0x8d0 als **x1**
  P11 → w20 → HPMARM +0x8c0/+0x8d0 als **x5**
```

Gleiche Zuordnung in Ace-`execute4cc` und `AppleHPM::atomic4CC`.

### 4.2 Ace-UVDM-Caller (BELEGT)

| Caller | P10 | P11 |
|--------|-----|-----|
| writeAccess / readAccess | 0 | 0 |
| writeStream / readStream | 0 | 0 |
| setUVDMMode | 0 | 0 |
| resetAccess | 0 | 0 |

### 4.3 Deutung (STARKE INFERENZ)

Helper-Callshape (aus Callsites):

```text
(+0x8c0/+0x8d0)(this, x1=P10, w2=regAddr, x3=buf, w4=len, w5=P11)
```

| Arg | Rolle |
|-----|--------|
| **P10 (x1)** | Opaque HPM-Kontext/Target; **0** = Default über `Ace[+0x18]`-Binding |
| **reg (w2)** | Side-/Engine-Register (`0x13`/`0x09`/…) |
| **P11 (x5)** | Mode/Flags; **0** = Default (vgl. SPMI-`mode` 0x2/0x12 an *anderem* Objekt — nicht dieselbe Slot-Disc) |

**Nicht belegt:** ein Ace- oder UVDM-Pfad mit P10/P11 ≠ 0. Andere `atomic4CC`-Clients (Interface `execute4Cc`, interne HPM-Tools) könnten Nicht-Null nutzen — hier nicht verfolgt.

**Abgrenzung:** `AppleARMSPMIDevice(+0x8c0)=extRegisterWrite` hat Disc **`0xb21d`**; Ace/HPM-4CC-Write Disc **`0xe3a3`** — **andere Methode/anderes Objekt**.

---

## 5. Lib ↔ Ace Stream (Userspace-Brücke)

Lib (Phase 2.2/2.3):

| Lib | UC-Sel | Scalars |
|-----|-------:|---------|
| `writeStream` | 5 | VA, inLen8, protoLen8 |
| `readStream` | 3 | dataVA, outLen8, protoVA, protoLen16 |

Kernel Ace packt daraus EP-Nummern (vom Endpoint), `sUFC`, extData wie §2 — EP-Nummern kommen **nicht** aus Userspace-Scalars, sondern vom Endpoint-/Ace-Kontext (`localEP`/`remoteEP` als Ace-API-Args hinter UC).

---

## 6. Artefaktindex

| Datei | Inhalt |
|-------|--------|
| `ace_writeStream.txt` | `sUFC` + extData + `execute4cc` |
| `ace_readStream.txt` | Read-Bit + outLen |
| `ace_setUVDMMode.txt` | `mUFC` |
| `ace_resetAccess.txt` | Reset-Flag in extData |
| `hpm_atomic4CC_helpers.txt` | P10/P11 → x1/x5 |

---

## Fazit

Stream ist Access mit **`sUFC`** und **anderem extData** (kein Offset, Proto-/Längenbytes, Read-Bit). **P10/P11 sind für den gesamten Ace-UVDM-Pfad tot (immer 0)** und nur als passthrough an die HPM-Register-Helpers verdrahtet — der praktische Wire-Pfad hängt nicht an ihnen.
