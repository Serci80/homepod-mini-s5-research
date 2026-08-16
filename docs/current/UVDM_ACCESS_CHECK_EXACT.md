# UVDM Access Check — exakt (0xe00002c1)

## Ergebnis in einem Satz

**BELEGT:** `AppleUVDMUserClient::initWithTask` scheitert, wenn `IOUserClient::clientHasPrivilege(securityToken, "root")` nicht erfolgreich ist; `clientHasPrivilege` materialisiert bei Fehlschlag den Immediate **`0xe00002c1`**.

## Reihenfolge — BELEGT

```
1. super::initWithTask(...)           // via GOT
2. task != NULL && super == true
3. clientHasPrivilege(token, "root")  // kIOClientPrivilegeAdministrator
4a. success (w0==0) → return true; later start() sets entitlement property
4b. fail (w0!=0) → IOLog admin message → return false
```

**Kein** `copyClientEntitlement` in diesem Kext.

## AND / OR

| Kontext | Logik | Status |
|---------|-------|--------|
| UVDM `initWithTask` | **nur** Admin/root | BELEGT |
| UVDM Entitlement-Property | gesetzt in `start`, **nach** init | BELEGT setzen; Erzwingung später STARKE INFERENZ |
| HPM (Vergleich) | Admin **OR** `com.apple.USBCEntitlement` | BELEGT @ `0xfffffe0009e09ffc` |

## Welcher Zweig liefert `0xe00002c1`?

| Stufe | Beleg |
|-------|-------|
| Immediate erzeugt | `clientHasPrivilege` @ `0xfffffe00090ebd48` / Root-Pfad `csel` @ `0xfffffe00090ebee4` | BELEGT |
| UVDM entscheidet Fail | `cbz w0, success` @ `0xfffffe000a84a640`; sonst Log+`false` | BELEGT |
| Userspace `IOServiceOpen` (uid≠0, 2026-08-02 live) | **`0xe00002c2`** BadArgument | **BELEGT** `artifacts/uvdm_live_test/run_user.txt` |
| Remap `false`→IOReturn | live: Open scheitert als `0xe00002c2`, nicht als `0xe00002c1` | **STARKE INFERENZ** `newUserClient` mappt `initWithTask==false` → BadArgument; `0xe00002c1` bleibt interne Privilege-API-Rückgabe |

## Geprüfte / nicht gefundene Mechanismen

| Mechanismus | Befund |
|-------------|--------|
| `IOUserClientEntitlements` String | BELEGT; gesetzt in `start` |
| `com.apple.private.AppleUVDMUserClient.access` | BELEGT String+setProperty |
| `clientHasPrivilege` | BELEGT Call |
| `copyClientEntitlement` | **fehlt** in AppleUVDM |
| Audit token / Team ID / SIP / Sandbox / Bundle-Whitelist | **kein** UVDM-spezifischer Codepfad gefunden |
| Platform binary | STARKE INFERENZ nur generisch für private Entitlements |

## Live Root (2026-08-02) — BELEGT

| Prozess | Open-Ergebnis |
|---------|---------------|
| uid=501 | `0xe00002c2` (`write_test_user.txt`) |
| uid=0 | `0xe00002c1` (`write_test_root.txt`) |

**BELEGT:** Root allein öffnet den UserClient **nicht**.  
**STARKE INFERENZ:** `0xe00002c1` unter Root kommt vom IOKit-`IOUserClientEntitlements`-Gate (`com.apple.private.AppleUVDMUserClient.access`), nicht vom Admin-`false`→BadArgument-Pfad.

## Was nicht beweisbar ist

- Exakte IOKit-Stelle, die unter Root `0xe00002c1` an Userspace liefert (UVDM hat kein `copyClientEntitlement`)
- Ob ein Prozess mit dem private Entitlement **ohne** Root öffnen könnte (UVDM `initWithTask` verlangt Admin — BELEGT)

Siehe auch `artifacts/kernel_entitlement_refs.txt`.
