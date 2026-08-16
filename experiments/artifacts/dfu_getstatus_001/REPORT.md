# DFU_GETSTATUS_001

**Gerät:** AudioAccessory5,1 / b520ap / CPID `0x8006` · SecureROM-DFU  
**Request (genau 1×):** `bmRequestType=0xA1` `bRequest=0x03` `wValue=0` `wIndex=0` `wLength=6`  
**Danach:** genau 1× `irecovery -q` · kein DNLOAD/ABORT/CLRSTATUS/Reset/VDM

## Rohantwort — FAKT

```
00 32 00 00 02 00
```

| Feld | Roh | Dekodiert | Label |
|------|-----|-----------|-------|
| bStatus | `0x00` | **OK** | FAKT |
| bwPollTimeout | `32 00 00` (LE24) | **50 ms** | FAKT |
| bState | `0x02` | **dfuIDLE** | FAKT |
| iString | `0x00` | 0 (kein Status-String) | FAKT |

## Nachkontrolle — FAKT

`irecovery -q`: weiterhin `MODE: DFU`, CPID `0x8006`, PRODUCT/MODEL bestätigt, NONC unverändert vs. vor GETSTATUS-Session.

## Host-Hinweis

`libusb_claim_interface(0)` war nötig für Class-Interface-IN; keine DFU-Class-Schreibrequests, kein SET_INTERFACE-Aufruf im Tool.

## Artefakte

- `artifacts/dfu_getstatus_001/getstatus_raw.bin`
- `artifacts/dfu_getstatus_001/getstatus_result.txt`
- `artifacts/dfu_getstatus_001/irecovery_q_after.txt`
