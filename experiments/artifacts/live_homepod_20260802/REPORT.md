# Live HomePod mini Test — 2026-08-02

**Autorisierung:** Nutzer erlaubt Tests/Writes am angeschlossenen HomePod mini.  
**Grenze:** Kein Entitlement-/AMFI-Bypass. UserClient bleibt ohne `com.apple.private.AppleUVDMUserClient.access` zu.

## Live bestätigt (uid=501)

### HomePod @ Port-USB-C@1

| Property | Wert |
|----------|------|
| Product | HomePod |
| VID/PID | `0x05AC` / `0x7700` (30464) |
| Protocol EP Length | 44 |
| Number of VDOs | 3 |
| Data EPs | 1 |
| DataEP1 Protocol | **IECS Protocol / ID 4** |
| DataEP1 EP Length | **76** |
| IOUserClientClass | AppleUVDMUserClient |
| IOCFPlugInTypes | UUID `10903A4F-…` → AppleUVDMLib.plugin |

### 20W Adapter @ Port-USB-C@2 (Nebenfund)

| Property | Wert |
|----------|------|
| User String | 20W USB-C Power Adapter |
| FW | 01050068 / HW 1.0 / Model 0x700F |
| EP Length | 512, 2 DataEPs, 9 VDOs |
| DataEP Protocol props | **absent** (nur SOP + UserClientClass) |

### Open-Matrix (user uid=501)

| Target | type 0–3 | Ergebnis |
|--------|----------|----------|
| Protocol (beide) | alle | **`0xe00002c7`** unsupported |
| HomePod DataEP1 | alle | **`0xe00002c2`** BadArgument |
| Adapter DataEP1/2 | alle | **`0xe00002c2`** |
| CFPlugIn create (alle EPs) | — | **`0xe00002be`** resource shortage |

### Open-Matrix (**root uid=0** — BELEGT 2026-08-02)

| Target | type 0–3 | Ergebnis |
|--------|----------|----------|
| Protocol (beide) | alle | **`0xe00002c7`** (unverändert) |
| HomePod DataEP1 | alle | **`0xe00002c1`** privilege violation |
| Adapter DataEP1/2 | alle | **`0xe00002c1`** |
| CFPlugIn | — | **`0xe00002be`** |
| `uvdm_write_test --write` | — | **`0xe00002c1`**, kein Selektor |

**BELEGT:** Root allein reicht nicht. Open-Typen 0–3 ändern nichts. Adapter-EPs denselben Entitlement-Fail.

Roh: `run_user.txt`, `run_root.txt`.

### Logs

`log show` 1h auf UVDM/aUFC/atomic4cc: **keine** Treffer (kein Debug-Logging aktiv / kein erfolgreicher 4CC-Traffic von Userspace).

### USB-Device-Ebene

`system_profiler SPUSBDataType` / `idevice_id`: HomePod erscheint **nicht** als klassisches USBMux-Gerät in diesem Lauf — nur UVDM/CC-Registry (passt zu Accessory-über-PD, nicht DFU/`0x1227`).

## Statik-Nachzug (execute4cc)

`Ace::execute4cc` → `[HPMARM+vtable 0x8d0]` (gleicher Slot wie in `atomic4CC`).  
Bei Bedarf Response-Vergleich mit FourCC **`!CMD`** (`memcmp` 4 Bytes) — Statuspfad **BELEGT** in Disasm.

FourCCs unverändert: `aUFC`/`sUFC`/`mUFC`/`pUFC`.

## Fazit

Geräte-Schreibfreigabe ≠ Kernel-UserClient-Freigabe.  
Alles Beobachtbare am Live-HomePod ist bestätigt; der **aUFC-Write-/Read-Kanal** ist hostseitig weiter gesperrt.

Rohdaten: `run_user.txt`, `ep_with_parents.txt`, `ioreg_*.txt`.


## Update

UserClient-Dispatch: **`artifacts/userclient_dispatch_phase/REPORT.md`** (7 Selektoren; Entitlement in `start`; Admin in `initWithTask`).
