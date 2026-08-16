# UVDM-RE-002 — Abschlussbericht

**Datum:** 2026-08-02  
**Methode:** Boot-Kernelcache dekomprimiert → `ipsw kernel extract` → `nm` / `ipsw macho disass`  
**Kexts:** `artifacts/kernel_extract/com.apple.driver.AppleUVDM` (+ Driver, AppleHPM)

---

## Kurzantworten (1–14)

### 1. Wo entsteht `0xe00002c1` exakt?

**BELEGT:** In `IOUserClient::clientHasPrivilege` — bei fehlgeschlagenem Privilege-Check wird `mov w0, #0x2c1` / `movk #0xe000` ausgeführt (`com.apple.kernel` @ `0xfffffe00090ebd48`, Root-Pfad @ `0xfffffe00090ebee4`–`0xfffffe00090ebef4` mit `csel`).

**BELEGT Aufrufer in UVDM:** `AppleUVDMUserClient::initWithTask` @ `0xfffffe000a84a5e0` ruft `clientHasPrivilege(securityToken, "root")` @ `0xfffffe000a84a63c` auf. Bei `w0 ≠ 0`: IOLog „admin priviledge“, `return false`.

**STARKE INFERENZ:** Fehlschlag folgt dem Root/Admin-Check in `initWithTask`.  
**BELEGT live (2026-08-02):**
- uid=501 → Open **`0xe00002c2`** (BadArgument) — Admin-Fail in `initWithTask`
- uid=0 → Open **`0xe00002c1`** (NotPrivileged) — Root reicht **nicht**; Entitlement-Gate

Siehe `artifacts/uvdm_live_test/RESULTS.md` / `write_test_root.txt`.

### 2. Welche Prüfungen führen dorthin?

| Prüfung | Ort | Status |
|---------|-----|--------|
| `clientHasPrivilege(token, "root")` (= Admin) | `initWithTask` | **BELEGT** |
| `copyClientEntitlement(...)` | — | **nicht** in AppleUVDM (kein Import) |
| Property `IOUserClientEntitlements` = `com.apple.private.AppleUVDMUserClient.access` | gesetzt in `start` @ `0xfffffe000a84a478` | **BELEGT** setzen; Check beim Open **nicht** in `initWithTask` |

### 3. Entitlement, Admin/root oder beides?

**Für den Open (`initWithTask`): nur Admin/root** — BELEGT.  
**Entitlement:** wird in `start` als Property registriert (nach erfolgreichem `initWithTask`) — BELEGT. Ob IOKit es später bei Methods erzwingt: **STARKE INFERENZ** (Standard-`IOUserClientEntitlements`-Mechanismus), nicht in UVDM-`initWithTask` disassembriert.

### 4. AND/OR-Logik?

**UVDM Open:** nur Admin — keine OR/AND mit Entitlement in `initWithTask` (**BELEGT**).  
**Kontrast HPM** (`AppleHPMUserClient::initWithTask` @ `0xfffffe0009e09ffc`): Admin **OR** Entitlement `com.apple.USBCEntitlement` — **BELEGT** Disasm.

### 5. Dispatch-Tabelle?

`AppleUVDMUserClient::externalMethod` @ `0xfffffe000a84ab28` → `IOUserClient2022::dispatchExternalMethod` mit  
`dispatchArray` @ `0xfffffe0008226d88`, **`count = 7`** (`mov w4, #0x7`).  
Einträge 0–6: `_open`, `_close`, `readAccess`, `readStream`, `writeAccess`, `writeStream`, `getTransportParameters`.  
→ `artifacts/kernel_dispatch_map.csv`

### 6. Sicher read-only?

Selector **2** `readAccess`, **3** `readStream`, **6** `getTransportParameters` — **BELEGT** (Dispatch + Handler-Namen/Seiteneffekt-Analyse).

### 7. State / Write?

| Sel | Handler | Klasse |
|-----|---------|--------|
| 0 | `_open` | STATE CHANGE |
| 1 | `_close` | STATE CHANGE |
| 4 | `writeAccess` | WRITE |
| 5 | `writeStream` | WRITE |
| 7 (Lib) | `lockBus`/`unlockBus` | siehe §8 |

### 8. Selectoren > 7?

**Kernel-Dispatch: nein** — nur 0–6 (`count=7`).  
`lockBus`/`unlockBus`-Symbole existieren (@ `0xfffffe000a84bbb4` / `0xfffffe000a84bcbc`), sind aber **nicht** in `dispatchArray` — **BELEGT**. Lib-Selector **7** hat damit **keinen** Dispatch-Eintrag (**STARKE INFERENZ:** ungültiger Selector zur Laufzeit).

### 9. `AppleUVDMTransportParameters`?

**Größe 4 Bytes** — BELEGT (Dispatch `checkStructureOutputSize=4`, Lib `outSize=4`, Ace-Fill).  
`AppleUVDMAceInterface::getTransportParameters` @ `0xfffffe000a84eff4`:

| Off | Width | Wert (Ace) | Bedeutung |
|-----|-------|------------|-----------|
| +0 | u16 | `0x40` | **STARKE INFERENZ** Max-Länge (64); passt zu Strings/IOMalloc(0x40) |
| +2 | u8 | `0x10` | UNBEKANNT |
| +3 | u8 | `0x14` | UNBEKANNT |

### 10. IECS im belegten Kontext?

Kernel-Stringliste: `IECS Protocol` als Endpoint-Typ (Live Protocol ID **4**). Parallel: `AppleHPMIECS::{hpmIECSRead,hpmIECSWrite}`, `AppleHPMARMI2C::{read,write}IECSReg` — lokaler HPM-Registerkanal.  
**STARKE INFERENZ:** UVDM-`DataEP1` exponiert denselben IECS-*Begriff* remote über PD/UVDM.  
**Kein Beleg** für SecureROM/DFU-Steuerung.

### 11. Welche Klasse spricht mit Hardware?

**STARKE INFERENZ:** `IOPortTransportProtocolAppleUVDM` (+ `AppleUVDMPDControllerInterface` / Ace) über `IOPortTransportComponentCC` → USB-C CC/PD/HPM.  
UserClient → `AppleUVDMEndpoint` → Interface @ `+0xb0` → Ace/PD-VTable.  
`AppleHPMIECS` = paralleler lokaler Stack (**BELEGT** eigene Klasse).

### 12. Legitimer Apple-Client?

**Keiner** auf Consumer-OS (Phase1+2). Siehe `UVDM_LEGITIMATE_CLIENTS_PHASE2.md`.

### 13. Unbekannt

- Volständige `newUserClient`-Remap `false`→IOReturn  
- Ob Entitlement nach `start` Methods blockt  
- Felder +2/+3 von TransportParameters  
- Ob Lib-sel7 absichtlich tot ist  
- IECS-Payload-Semantik HomePod  
- Interner berechtigter Client  

### 14. Dateien

**Neu:** alle `docs/UVDM_KERNEL_*.md`, `UVDM_USERCLIENT_DISASM.md`, `UVDM_ACCESS_CHECK_EXACT.md`, `UVDM_DISPATCH_TABLE.md`, `UVDM_TRANSPORT_PARAMETERS.md`, `UVDM_IECS_ANALYSIS.md`, `UVDM_KERNEL_CALLGRAPH.md`, `UVDM_LEGITIMATE_CLIENTS_PHASE2.md`, `UVDM_RE_002_REPORT.md`; `artifacts/kernel_*`, `artifacts/kernel_extract/*`, `legitimate_client_candidates_phase2.csv`.
