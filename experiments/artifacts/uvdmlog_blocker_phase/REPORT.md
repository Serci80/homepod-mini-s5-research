# uvdmlog-Blocker + Register/Reg0-Header — 2026-08-02

**Artefakte:** `artifacts/uvdmlog_blocker_phase/`, `artifacts/spmi_register_header_phase/`

## Kurzfazit

1. **`nvram boot-args="uvdmlog=7"` schlägt fehl:** `(iokit/common) not permitted` — SIP **enabled**, Custom-Boot-Args unter Full Security gesperrt.  
2. `log stream` auf UVDM/`extData` bleibt leer (Default `uvdmlog=1` → Ace/Endpoint-Verbose aus). HomePod-UVDM-Registry weiterhin live.  
3. Register-/Reg0-Header (SPMI) jetzt BELEGT — schließt die Lücke neben Extended.

---

## A. `uvdmlog` Blocker (BELEGT)

| Check | Ergebnis |
|-------|----------|
| `sudo nvram boot-args="uvdmlog=7"` | **not permitted** (User-Terminal) |
| `csrutil status` | **System Integrity Protection status: enabled** |
| `nvram boot-args` | Variable **nicht gesetzt** / nicht lesbar |
| `log show` 30m UVDM/extData | **keine Treffer** |
| HomePod Endpoint | weiterhin IECS/4, EP Length 76, SOP |

### Bedeutung

`PE_parse_boot_argn("uvdmlog")` → Default **1** (nur Bit0). Bit1 (Ace) / Bit2 (Endpoint/HPM) bleiben aus → keine `extData:`-IOLogs.

### Wie Boot-Args auf Apple Silicon freigeben (nur Doku, User-Entscheidung)

Unter **Full Security** sind Custom-`boot-args` absichtlich blockiert. Typischer Weg:

1. Recovery → **Startup Security Utility** → **Reduced Security** (u. a. „user management of kernel extensions“ / Boot-Args je nach macOS-Version).  
2. Danach erneut: `sudo nvram boot-args="uvdmlog=7"` → Reboot.  
3. Optional prüfen: `nvram boot-args` zeigt den Wert.

**Kein** Entitlement-/AMFI-Bypass; nur NVRAM-Policy. Ohne Reduced Security ist Verbose-UVDM-Log **nicht** erreichbar.

`log stream` ohne gesetztes Arg ist erwartbar nutzlos für `extData`.

---

## B. Register-Header (`registerReadWriteCommand`) — BELEGT

Nur **cmd 5/6** (`registerWrite` / `registerRead`). Preconditions:

| Check | Wert |
|-------|------|
| `addr` (`+0x14`) | **≤ `0x1f`** (5-Bit-Reg) |
| `len` (`+0x08`) | **1** |
| Daten | `buf[0]` = `*(uint8_t*)command[+0x18]` |

Header (32-bit → Queue):

```
opcode = spmiCmdMapping[cmd]     // 5→0x40, 6→0x60
SID    = controller[+0x194]
flag   = 0x8000 wenn bool-Arg gesetzt, sonst 0

Write-Pfad (Daten im Header):
  header = flag | (addr << 16) | (data << 24) | (SID << 8) | opcode

Read-Pfad (kein Datenbyte outbound):
  header = flag | (addr << 16) | (SID << 8) | opcode
```

Zwei Pfade im Code (`ands` auf `cmd-1`); semantisch Write inkl. `data<<24`, Read ohne. Busy `[+0x1b1]=1`, dann `str` Header.

HPM-Poll: `registerRead(0, &st, mode)` → Opcode **`0x60`**, addr **0**, SID **`0xC`** (`hpm0@C`).

---

## C. Reg0-Header (`performPayloadlessTransaction`) — BELEGT

**cmd 7** (`register0Write`) geht **nicht** über Register-R/W, sondern Payloadless.

Für cmd==7 zusätzlich: `addr==0`, `len==1`.

```
data   = buf[0]                    // HPM-Regadresse
header = flag8000 | (data << 24) | (SID << 8) | 0x80
```

Opcode fest **`0x80`** (entspricht `spmiCmdMapping[7]`).

---

## D. HPM-Host: alle drei Header-Typen

| HPM-Schritt | cmd | Handler | Opcode | Inhalt |
|-------------|-----|---------|--------|--------|
| Reg wählen | 7 | Payloadless | `0x80` | data=HPM-Reg |
| Poll bereit | 6 | Register R/W | `0x60` | addr=0 |
| Payload W | 1 | Extended | `0x00\|(n-1)` | addr=`0xa0` |
| Payload R | 2 | Extended | `0x20\|(n-1)` | addr=`0x20` |

---

## Nächstes

1. **User:** Reduced Security → `uvdmlog=7` → Reboot → `log stream` (wenn gewünscht).  
2. Sonst: SID/`AppleARMSPMIConfig` für `hpm0` aus DT; oder Abschlussbericht der Gesamt-Kette.

## Policy

Kein SIP-Disable durch den Agenten. Kein Entitlement-Bypass.
