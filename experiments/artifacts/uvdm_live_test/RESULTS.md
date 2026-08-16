# UVDM Live Test — HomePod mini (RE-002 Validation)

**Datum:** 2026-08-02  
**Gerät:** HomePod an USB-C (live `ioreg`)  
**Probes:** `uvdm_re002_validate`, `uvdm_write_test`  
**Write-Autorisierung:** ja (Testobjekt) — technisch trotzdem blockiert  
**Policy:** kein Entitlement-/AMFI-Bypass

## Ergebnisse

| Test | Erwartung (RE) | Live | Status |
|------|----------------|------|--------|
| T1 HomePod VID/PID `0x05AC`/`0x7700` | ja | 1452 / 30464 | **PASS** |
| T2 Protocol EP Length | 44 | 44 | **PASS** |
| T3 Protocol `IOServiceOpen` | `0xe00002c7` | `0xe00002c7` unsupported | **PASS** |
| T4 DataEP1 IECS / ID 4 | ja | IECS Protocol / 4 | **PASS** |
| T5 DataEP1 EP Length | 76 | 76 | **PASS** |
| T6 `IOUserClientClass` | AppleUVDMUserClient | AppleUVDMUserClient | **PASS** |
| T7 Endpoint Open uid=501 | verweigert | **`0xe00002c2`** BadArgument | **PASS** (verweigert) |
| T8 Endpoint Open **uid=0** | ? | **`0xe00002c1`** privilege violation | **BELEGT** |
| T9 CFPlugIn create | optional | `0xe00002be` resource shortage | UNGEKLÄRT |

Rohlogs: `run_user.txt`, `write_test_user.txt`, `write_test_root.txt`

## Fehlercode-Matrix (BELEGT live)

| Prozess | `IOServiceOpen(AppleUVDMEndpoint)` | Bedeutung |
|---------|--------------------------------------|-----------|
| uid=501 | `0xe00002c2` | Admin-Check in `initWithTask` fail → `false` → BadArgument |
| **uid=0 / euid=0** | **`0xe00002c1`** | Admin-Check vermutlich OK; Open scheitert trotzdem mit NotPrivileged |

## Schlussfolgerung Access Gate

**BELEGT:** Root allein reicht **nicht**.

**STARKE INFERENZ:** Nach erfolgreichem Admin-Check erzwingt IOKit die Property  
`IOUserClientEntitlements` = `com.apple.private.AppleUVDMUserClient.access`  
und liefert Userspace **`0xe00002c1`**. (In UVDM-`initWithTask` kein `copyClientEntitlement`; Property wird in `start` gesetzt.)

Ohne dieses private Entitlement: **kein** UserClient, **keine** Selektoren, **keine** Writes — unabhängig von der Geräte-Schreibfreigabe.

## Was bestätigt ist

- HomePod-UVDM-Identität und IECS-Endpoint-Properties  
- Protocol-Open unsupported  
- Dual-Gate: Admin **und** private Entitlement  
- Write-Pfad nicht erreichbar ohne Apple-signierten entitled Client  

## Was nicht getestet wurde

- Selector 0–6 nach erfolgreichem Open  
- `getTransportParameters`-Inhalt  
- Verhalten mit echtem Entitlement (kein Consumer-Client gefunden)  
