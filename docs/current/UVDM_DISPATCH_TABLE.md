# UVDM Dispatch Table (Kernel)

**Quelle:** `AppleUVDMUserClient::externalMethod` + `dispatchArray` @ `0xfffffe0008226d88`  
**Typ:** `IOExternalMethodDispatch2022` via `IOUserClient2022::dispatchExternalMethod`  
**Count:** **7** (`mov w4,#7`) — BELEGT

## Mapping Lib → Kernel

| Sel | Lib-API | Typ | ScalIn | ScalOut | StructIn | StructOut | Kernel-Handler | Klasse | Fehlerpfade (Strings/Returns) |
|-----|---------|-----|--------|---------|----------|-----------|----------------|--------|-------------------------------|
| 0 | openEndpoint | scalar | 0 | 0 | 0 | 0 | `_open` @ `…a850` | STATE | `0xe00002cd` wenn open fails |
| 1 | closeEndpoint | scalar | 0 | 0 | 0 | 0 | `_close` @ `…a9c8` | STATE | client mismatch logs |
| 2 | readAccess | scalar | 3 | 2 | 0 | 0 | `readAccess` @ `…ab44` | READ-ONLY | Not attached `0xe00002d9`; buffer errors |
| 3 | readStream | scalar | 4 | 2 | 0 | 0 | `readStream` @ `…aea4` | READ-ONLY | dito |
| 4 | writeAccess | scalar | 3 | 1 | 0 | 0 | `writeAccess` @ `…b454` | WRITE | dito |
| 5 | writeStream | scalar | 3 | 1 | 0 | 0 | `writeStream` @ `…b788` | WRITE | dito |
| 6 | getTransportParameters | struct | 0 | 0 | 0 | **4** | `getTransportParameters` @ `…baf8` | READ-ONLY | Not attached `0xe00002d9` |
| 7 | lockBus/unlockBus | scalar | 1/0 | 0 | 0 | 0 | Handler existieren, **nicht** in Tabelle | UNKNOWN | Lib sendet 7; Dispatch nur 0–6 |

## Selectoren > 7

**Keine** weiteren Dispatch-Einträge — BELEGT (`count=7`, Array-Ende vor `AppleUVDMEndpointInterface::metaClass` @ `0xfffffe0008226ea0`).

## Seiteneffekte

- 0/1: Endpoint open/close (exklusiv; Kernel-String „exclusive access“)
- 2/3: Device-Read über Endpoint
- 4/5: Device-Write
- 6: 4-Byte-Parameterblock lesen
- 7: Bus-Lock — nur wenn jemals dispatched (derzeit nicht)

CSV: `artifacts/kernel_dispatch_map.csv`
