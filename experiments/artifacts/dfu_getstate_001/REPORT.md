# DFU_GETSTATE_001

**Request (genau 1×):** `bmRequestType=0xA1` `bRequest=0x05` `wValue=0` `wIndex=0` `wLength=1`  
**Danach:** genau 1× `irecovery -q` · kein DNLOAD/ABORT/CLRSTATUS/Reset/Restore

## Rohantwort — FAKT

```
02
```

| Feld | Wert | Label |
|------|------|-------|
| bState | `0x02` (2) **dfuIDLE** | FAKT |

## Nachkontrolle — FAKT

```
CPID: 0x8006
CPRV: 0x11
BDID: 0x22
ECID: <REDACTED_DEVICE_ID>
CPFM: 0x03
SCEP: 0x01
IBFL: 0x3c
SRTG: iBoot-3988.0.0.2.12
SRNM: N/A
IMEI: N/A
NONC: <REDACTED_NONCE>
SNON: <REDACTED_NONCE>
MODE: DFU
PRODUCT: AudioAccessory5,1
MODEL: b520ap
NAME: HomePod mini
```

## Artefakte

- `getstate_raw.bin`
- `getstate_result.txt`
- `irecovery_q_after.txt`
