# UVDM UserClient Access Check — `0xe00002c1`

**Fehler:** `0xe00002c1` = `kIOReturnNotPrivileged` („privilege violation“)  
**Beobachtung:** Direct `IOServiceOpen` auf `AppleUVDMEndpoint` (Probe `POD1/uvdm_endpoint_probe.c`) liefert genau diesen Code.  
**Policy:** nur Ursache kartieren — kein Bypass.

---

## 1. Wo der Open passiert

| Pfad | Ort | Status |
|------|-----|--------|
| Direct Client | `IOServiceOpen(endpoint, task, type=0, &conn)` | BELEGT (User-Probe) |
| Legitimer Plugin-Pfad | `AppleUVDMLibPriv::startStatic` @ `0x928` → `_IOServiceOpen` type `0` | BELEGT Disasm |
| `openEndpoint` | **kein** `IOServiceOpen`; Scalar-Selector `0` auf bereits offenem Connect | BELEGT Disasm @ `0x9b0` |

→ Die Privilege-Violation entsteht bei **UserClient-Erzeugung** (`IOServiceOpen` / `initWithTask`), nicht erst bei `openEndpoint`.

---

## 2. Kernel-Hinweise (String-Cluster)

Quelle: `evidence/runs/20260716_182847_H_IPSW1_full/strings/kernelcache_decompressed.strings.txt` ~75508–75527  
(AppleUVDM-Treiber im Kernelimage; auf Disk keine `MacOS/AppleUVDM`-Binary.)

Adjacent / relevant:

```text
AppleUVDMUserClient
site.AppleUVDMUserClient
%s::%s - Provider not an AppleUVDMEndpoint
IOUserClientDefaultLocking
IOUserClientDefaultLockingSetProperties
IOUserClientDefaultLockingSingleThreadExternalMethod
IOUserClientEntitlements
com.apple.private.AppleUVDMUserClient.access
root
%s::%s - User client does NOT have admin priviledge!
initWithTask
%s::%s - Attempting to open for a different client
open
...
%s::%s - Endpoint provider open() failed. Already opened for exclsuive access by another service
```

### Auswertung

| Mechanismus | Evidenz | Rolle für `0xe00002c1` | Status |
|-------------|---------|------------------------|--------|
| **Private Entitlement** | String `com.apple.private.AppleUVDMUserClient.access` direkt nach `IOUserClientEntitlements` | Standard-IOKit-Entitlement-Gate am UserClient | **BELEGT** String; **STARKE INFERENZ** als Check in `initWithTask` |
| **Admin / root** | String `root` + „does NOT have admin priviledge!“ vor `initWithTask` | Zusätzliche Privilegien-Prüfung | **BELEGT** String; **STARKE INFERENZ** als zweite Bedingung |
| Platform-Binary / Team-ID | Plugin: `TeamIdentifier=not set`, `Platform identifier=26`, Authority Software Signing | Client muss Apple-plattformsigniert + Entitlement tragen | STARKE INFERENZ (typisch für `com.apple.private.*`) |
| Audit Token | nicht als eigener String am UVDM-Cluster | oft indirekt über Entitlement-Lookup | UNBEKANNT für UVDM-spezifisch |
| Code-Signing Flags | Plugin `flags=0x0(none)` | — | BELEGT für Plugin; Client-Flags UNBEKANNT |
| SIP | kein UVDM-spezifischer String | — | UNBEKANNT / nicht belegt |
| Sandbox-Ausnahmen | kein UVDM-String in gescannten Daemons | — | UNBEKANNT |
| Spezifische Bundle-IDs | kein Treffer `AppleUVDMUserClient.access` in Customer-Userspace | Allowlist nicht gefunden | UNBEKANNT (vermutlich Entitlement-only) |
| Exclusive open | „Already opened for exclusive access“ | anderer Fehlerpfad nach erfolgreichem Privilege-Check | BELEGT String; nicht `0xe00002c1`-Ursache der Probe |

---

## 3. Konkrete Antwort: Was verursacht `0xe00002c1`?

**STARKE INFERENZ (beste belegbare Aussage):**

`AppleUVDMUserClient::initWithTask` (bzw. der IOKit-Entitlement-Pfad über Property/`IOUserClientEntitlements`) verweigert Clients **ohne**

1. Entitlement **`com.apple.private.AppleUVDMUserClient.access`**, und/oder  
2. **Admin-/root-Privileg** (explizite Fehlermeldung im selben Cluster),

mit **`kIOReturnNotPrivileged` (`0xe00002c1`)**.

Ohne Kernel-Disassembly der `initWithTask`-Funktion (Binary nicht separat auf Disk) ist die exakte boolesche Verknüpfung (AND vs. OR, Reihenfolge) **UNBEKANNT**. Beide Checks sind string-seitig belegt und sitzen am Open-Pfad.

**Nicht** die Ursache: falscher Protocol-Open (`0xe00002c7` unsupported) — anderer Fehler, anderer Node.

---

## 4. Was bewusst nicht getan wurde

- Kein Entitlement-Spoofing / csflags-Manipulation  
- Kein Debugger-Attach an privileged processes  
- Kein Versuch, die Prüfung zu umgehen  

---

## 5. Offene Belege

- Disassembly von `AppleUVDMUserClient::initWithTask` aus Kernelcollection  
- Welcher Return-Code genau welchem fehlgeschlagenen Check zugeordnet ist  
- Ob „admin privilege“ = `geteuid()==0` oder `task_for_pid`/AMFI-Admin-Recht  
