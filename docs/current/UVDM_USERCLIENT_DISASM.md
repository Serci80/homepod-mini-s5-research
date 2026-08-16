# AppleUVDMUserClient — Disassembly-Karte

**Binary:** `artifacts/kernel_extract/com.apple.driver.AppleUVDM`  
**Textbasis:** `__TEXT_EXEC` @ `0xfffffe000a84a040`

Kennzeichnung: alle Adressen **BELEGT** (`nm -n` + `ipsw macho disass`), sofern nicht anders markiert.

## Methodenübersicht

| Symbol | VA | Größe | Callees / Notes |
|--------|-----|-------|-----------------|
| `AppleUVDMUserClient()` ctors | `…a238` / `…a290` | — | MetaClass |
| `start(IOService*)` | `0xfffffe000a84a2e8` | `0x1f4` | safeMetaCast EndpointInterface; super::start; setProperty×4 |
| `stop(IOService*)` | `0xfffffe000a84a4dc` | `0x88` | |
| `free()` | `0xfffffe000a84a564` | `0x7c` | |
| `initWithTask(task*,void*,uint32,OSDictionary*)` | `0xfffffe000a84a5e0` | `0xac` | super; **clientHasPrivilege("root")** |
| `open` / `_open` | `…a68c` / `…a850` | — | sel0 wrapper |
| `close` / `_close` | `…a8c0` / `…a9c8` | — | sel1 |
| `terminate` | `0xfffffe000a84aa30` | — | |
| `clientClose` | `0xfffffe000a84aaac` | `0x48` | |
| `clientDied` | `0xfffffe000a84aaf4` | `0x34` | |
| `externalMethod` | `0xfffffe000a84ab28` | `0x1c` | → `IOUserClient2022::dispatchExternalMethod`, count=7 |
| `readAccess` | `0xfffffe000a84ab44` | `0x360` | sel2 |
| `readStream` | `0xfffffe000a84aea4` | `0x5b0` | sel3 |
| `writeAccess` | `0xfffffe000a84b454` | `0x334` | sel4 |
| `writeStream` | `0xfffffe000a84b788` | `0x370` | sel5 |
| `getTransportParameters` | `0xfffffe000a84baf8` | `0xbc` | sel6; vtable fwd +0x8a0 |
| `lockBus` | `0xfffffe000a84bbb4` | `0x108` | **nicht** in dispatchArray |
| `unlockBus` | `0xfffffe000a84bcbc` | — | **nicht** in dispatchArray |

`registerNotificationPort` / `setProperties` / `getTargetAndMethodForIndex`: **keine** Overrides in diesem Kext (nur Super-Imports) — BELEGT nm.

## `initWithTask` — Kontrollfluss (BELEGT)

```
@0xfffffe000a84a5e0
  save regs; x19=this, x20=task, x21=securityToken
  blraa super::initWithTask (GOT+0x928)
  if task==NULL || super==false → return false
  clientHasPrivilege(securityToken, "root")
  if result != 0:
       IOLog("%s::%s - User client does NOT have admin priviledge!\n",
             "AppleUVDMUserClient", "initWithTask")
       return false
  stp xzr, task, [this,#0xd8]   ; clear/set fields
  strb wzr, [this,#0xe8]
  return true
```

## `start` — Entitlement-Property (BELEGT)

```
safeMetaCast(provider, AppleUVDMEndpointInterface::metaClass)
  fail → IOLog Provider not AppleUVDMEndpoint; return false
super::start
setProperty("IOUserClientDefaultLocking", …)
setProperty("IOUserClientDefaultLockingSetProperties", …)
setProperty("IOUserClientDefaultLockingSingleThreadExternalMethod", …)
setProperty("IOUserClientEntitlements",
            "com.apple.private.AppleUVDMUserClient.access")  @0xfffffe000a84a478
return true
```

## `externalMethod` (BELEGT)

```
bti
adrp/add x3, dispatchArray @0xfffffe0008226d88
mov w4, #7
mov x5, this
mov x6, #0
b IOUserClient2022::dispatchExternalMethod
```

## `dispatchArray` @ `0xfffffe0008226d88` — BELEGT

40-Byte-Einträge × 7 (siehe `UVDM_DISPATCH_TABLE.md` / CSV).

## Nicht vorhanden

- `getTargetAndMethodForIndex` Override  
- `copyClientEntitlement` Import  
- ObjC  

CSV: `artifacts/kernel_methods.csv`
