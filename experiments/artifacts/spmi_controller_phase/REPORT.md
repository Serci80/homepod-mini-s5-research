# AppleSPMIController Wire / Command-Layout — 2026-08-02

**Artefakte:** `artifacts/spmi_controller_phase/`  
**Vorläufer:** `spmi_transfer_phase` (HPM→Device), `mac_host_hpm_phase` (Live Host)

## Kurzfazit

1. Device-`cmd`-Byte (`AppleARMSPMICommand+0x16`) ist ein **Index** in `spmiCmdMapping` → MIPI-SPMI-Opcode.  
2. `executeSPMICommand` dispatcht nach Index-Bitmaske auf Extended / Register / Payloadless.  
3. Extended-Request-Header (32-bit) packt **Addr | Last | SID | (Opcode|(len−1))** und geht in die HW-Queue.  
4. `uvdmlog=7` in dieser Session **nicht** setzbar (`sudo`/NVRAM blockiert).

## 1. `AppleARMSPMICommand`-Layout (BELEGT, aus Packern)

Stack-Command, von Device-APIs gefüllt, an Controller `+0x948` (`sendCommand`):

| Off | Feld | Quelle |
|-----|------|--------|
| `+0x00` | `AppleARMSPMIDevice*` | this |
| `+0x08` | Länge (`ulong`) bzw. intern `1` bei 1-Byte-Ops | API |
| `+0x10` | **opts/flags** (`uint`, HPM: `0x12`/`0x2`) | API |
| `+0x14` | **Adresse** (`ushort`) | API |
| `+0x16` | **cmd-Index** (`uchar`) | fest pro API |
| `+0x18` | Datenzeiger | API |

### cmd-Index → Opcode (`spmiCmdMapping`)

| Index | API | Opcode | SPMI-Bedeutung |
|------:|-----|--------|----------------|
| 0 | — | `0xFF` | ungültig |
| **1** | `extRegisterWrite` | **`0x00`** | Ext Reg Write |
| **2** | `extRegisterRead` | **`0x20`** | Ext Reg Read |
| 3 | `extRegisterWriteLong` | `0x30` | Ext Reg Write Long |
| 4 | `extRegisterReadLong` | `0x38` | Ext Reg Read Long |
| **5** | `registerWrite` | **`0x40`** | Reg Write |
| **6** | `registerRead` | **`0x60`** | Reg Read |
| **7** | `register0Write` | **`0x80`** | Reg0 Write |
| 8 | `cmdReset` | `0x10` | Reset |
| 9–11 | Sleep/Shutdown/Wakeup | `0x11`–`0x13` | Payloadless |

Roh-Blob: `__ZL14spmiCmdMapping` = `FF 00 20 30 38 40 60 80 10 11 12 13 …`

## 2. `executeSPMICommand` Dispatch (BELEGT)

```
cmd = command[+0x16]   // muss ≤ 0x11
mask = 1 << cmd

if mask & 0xf80:   // cmd 7..11
    performPayloadlessTransaction
elif mask & 0x60:  // cmd 5..6
    registerReadWriteCommand
elif mask & 0x1e:  // cmd 1..4
    extendedReadWriteCommand
else:
    return (error / no-op)
```

HPM-Pfad (Host): **7** (Reg0) + **6** (Reg-Read Poll) + **1/2** (Ext Write@`0xa0` / Read@`0x20`).

## 3. Extended Header-Bau (BELEGT)

In `extendedReadWriteCommand`, vor Queue-Write:

```
header =
    (addr << 16)
  | (last_chunk << 15)
  | ((len - 1) & …)          // niedriges Nibble/Byte mit Opcode verodert
  | (SID << 8)               // SID aus Controller[+0x194]
  | spmiCmdMapping[cmd]      // Basis-Opcode
```

- `addr` = `command[+0x14]` (HPM Write: **`0xa0`**, Read: **`0x20`**)  
- `len` = `command[+0x08]`  
- Opcode-Low-Byte = **`mapping[cmd] | (len−1)`** (klassisches SPMI Byte-Count-Encoding)  
- Header → MMIO/Queue (`controller[+0x180]` + Index); Busy-Flag `[+0x1b1]=1`

Log-Format vorhanden: `cmd:%u opts: 0x%08X`, `address 0x%X length:%u`.

## 4. Register-Pfad (BELEGT)

`registerReadWriteCommand`: liest ebenfalls `cmd[+0x16]` und `opts[+0x10]`; nutzt dieselbe Mapping-Tabelle.  
HPM-Poll: `registerRead(addr=0, …)` → Index **6** → Opcode **`0x60`**.

`register0Write`: Index **7**, 1 Datenbyte = HPM-Regadresse → Opcode **`0x80`**.

## 5. Einordnung HPM-Host-Kette

```
writeIECSReg: buf=[len][payload…]
  → writeRegs(reg, buf, len+1)
    → register0Write(reg)     // cmd7 / 0x80
    → poll registerRead(0)    // cmd6 / 0x60
    → extRegisterWrite(0xa0, payload, len)  // cmd1 / 0x00|…
      → executeSPMICommand → extendedReadWriteCommand
        → 32-bit Header + Payload → sn201202x
```

4CC/`aUFC`/UVDM bleiben oberhalb; dieses Framing ist der **lokale Mac-Host-Bus**.

## 6. Live (BELEGT)

| Item | Wert |
|------|------|
| Controller | `AppleSPMIController` / `aapl,spmi` |
| HPM-Provider | `AppleARMSPMIDevice` unter `nub-spmi-a0` (`hpm0@C`, `hpm1@A`) |
| IOReport | u. a. `ExtOp-WR` / `ExtOp-RD` Counters |
| `uvdmlog` | NVRAM leer / kein `sudo` in Agent-Session |

## 7. `uvdmlog` Status

| Check | Ergebnis |
|-------|----------|
| `nvram boot-args` | Variable nicht gesetzt / nicht lesbar ohne Rechte |
| `sudo nvram …` | in dieser Umgebung **nicht erlaubt** |
| Empfehlung | lokal im Terminal: `sudo nvram boot-args="uvdmlog=7"` (+ bestehende Args), Reboot, dann `log stream --predicate '…UVDM…'` |

## Nächstes (optional)

1. User setzt `uvdmlog=7` + Reboot → Live-`extData`.  
2. Register-Header-Bau analog Extended (`registerReadWriteCommand` Bitfelder).  
3. SID-Wert für `hpm0@C` aus DeviceTree/`AppleARMSPMIConfig`.

## Policy

Kein Entitlement-Bypass. Observational Live + Static RE only.


## Update

`uvdmlog` auf diesem Mac **not permitted** (SIP Full Security). Details + Register/Reg0-Header: **`artifacts/uvdmlog_blocker_phase/REPORT.md`**.
