# AppleUVDMUserClient Dispatch / Entitlements — 2026-08-02

**Artefakte:** `artifacts/userclient_dispatch_phase/`  
**Binaries:** `com.apple.driver.AppleUVDM` (KC HomePod + Mac `AppleUVDM.kext`)

## Kurzfazit

1. **7 Selektoren** (`externalMethod` → `dispatchExternalMethod`, count=`7`).  
2. **`initWithTask`**: Superclass-Init + **`clientHasPrivilege(..., "root")`** (Admin).  
3. **`start`**: setzt **`IOUserClientEntitlements` = `com.apple.private.AppleUVDMUserClient.access`**.  
4. Provider muss **`AppleUVDMEndpoint`** sein (nicht Protocol).  
5. Live: Root ohne Entitlement → **`0xe00002c1`**; erklärt den Blocker ohne Bypass.

## 1. `externalMethod` (BELEGT)

```
AppleUVDMUserClient::externalMethod(selector, argsOpaque*)
  x3 = &dispatchArray
  w4 = 7
  → IOUserClient2022::dispatchExternalMethod(...)
```

Dispatch-Array: `__ZZN19AppleUVDMUserClient14externalMethod...E13dispatchArray`  
PAC-Decode AppleUVDM: XOR **`0x0900c000`** auf Low-32.

### Selektor-Tabelle (BELEGT)

| Sel | Handler | scalarIn | structIn | scalarOut | structOut |
|-----|---------|----------|----------|-----------|-----------|
| **0** | `_open` | 0 | 0 | 0 | 0 |
| **1** | `_close` | 0 | 0 | 0 | 0 |
| **2** | `readAccess` | 3 | 2 | 0 | 0 |
| **3** | `readStream` | 4 | 2 | 0 | 0 |
| **4** | `writeAccess` | 3 | 1 | 0 | 0 |
| **5** | `writeStream` | 3 | 1 | 0 | 0 |
| **6** | `getTransportParameters` | 0 | `0x400000000`* | 0 | 0 |

\*2022-Dispatch-Encoding für Structure-Input (nicht rohe Bytezahl).

### Nicht in Dispatch (existieren als Methoden)

- `lockBus` / `unlockBus` — **kein** External-Selector in dem 7er-Array.

## 2. `initWithTask` (BELEGT)

```
bool initWithTask(task*, void* securityID, uint type, OSDictionary*)
  1. Superclass initWithTask (GOT)
  2. if !task || !super → false
  3. clientHasPrivilege(securityID, "root")
     - return==0 → OK (hat Admin)
     - sonst IOLog: "User client does NOT have admin priviledge!" → false
  4. clear fields @+0xd8/+0xe8; return true
```

**BELEGT:** Zusätzlich zu Entitlement wird **Admin/`root`-Privilege** verlangt.

## 3. `start` — Entitlement-Property (BELEGT)

Provider-Cast → **`AppleUVDMEndpointInterface`**; sonst:  
`"%s::%s - Provider not an AppleUVDMEndpoint"`.

Dann `setProperty` (bool true) für:

- `IOUserClientDefaultLocking`
- `IOUserClientDefaultLockingSetProperties`
- `IOUserClientDefaultLockingSingleThreadExternalMethod`

Dann Property:

| Key | Value |
|-----|--------|
| **`IOUserClientEntitlements`** | **`com.apple.private.AppleUVDMUserClient.access`** |

→ IOKit erzwingt dieses Entitlement für den UserClient.  
**Kein** Consumer-Prozess hält es → Live **`0xe00002c1`** (root) / Open-Fails.

## 4. `_open` / Provider-Open (BELEGT)

Selector 0 → UC-vtable `+0x600` `open(self, 0, null)`.  
Fail → **`0xe00002cd`** (`kIOReturnExclusiveAccess` / busy-Familie).

Log bei fremdem Client: `"Attempting to open for a different client"`.  
Endpoint-Exklusiv: `"Endpoint provider open() failed. Already opened..."`.

## 5. `readAccess` (UC) → Endpoint (BELEGT, Auszug)

- Default-Fehlerbasis `0xe00002bd`, bei inactive `+0x1c`.  
- Structure-Input: User-VA-Range → `IOMemoryDescriptor::withAddressRange(..., task*)`.  
- Log-Bit `_gAppleUVDMLogBootArgs` bit4: `"outBufLen %u"`.  
- Ruft Endpoint-`readAccess`-Pfad (weiter zu Ace/`aUFC`).

## 6. Abgleich Live-Fehlercodes

| Code | IOReturn | Live-Kontext |
|------|----------|--------------|
| `0xe00002c7` | unsupportedFunction | Protocol `IOServiceOpen` |
| `0xe00002c2` | badArgument | DataEP open uid=501 |
| `0xe00002c1` | notPrivileged | DataEP open uid=0 (kein Entitlement) |
| `0xe00002be` | noResources | CFPlugIn create |
| `0xe00002cd` | exclusiveAccess | `_open` Fail (Disasm) |

## 7. Mac-Host

`/System/Library/Extensions/AppleUVDM.kext` + `AppleUVDMDriver.kext` vorhanden.  
Personality Driver: `IOClass=IOPortTransportProtocolAppleUVDM`, Provider `IOPortTransportComponentCC`.  
Dieselbe UC-Klasse/`IOUserClientEntitlements`-Policy.

## Policy

Kein Entitlement-Spoofing, kein AMFI-Bypass — Analyse stoppt am dokumentierten Gate.

## Nächstes (optional)

1. Structure-Layouts der Sel 2–5 aus UC-Handlern (Offsets/Felder).  
2. Welcher Apple-Prozess das Entitlement trägt (strings in dyld_shared_cache).  
3. Live `uvdmlog=7` nach berechtigt-erreichbarem Client (falls vorhanden).


## Update — Phase 2.1

Vollständige Dispatch-Rekonstruktion: **`artifacts/uvdm_dispatch_phase21/REPORT.md`**.
