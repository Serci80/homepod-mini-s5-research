# SecureROM live validation

OUT: evidence/runs/20260716_204059_securerom_live

## Baseline
```
apple_usb_devices 1
0x12B0	4784	HomePod
has_1227 False
has_F014 False
has_12B0 True
has_1281 False

```

## MRE/SWD
- MRE dylib absent: True
- SWD/Astris ioreg hits: False

## Soft-reboot watch
```
 880 0x12B0
 294 none
   1 usb_pid

```

## Post dwell
```
 293 0x12B0
   1 usb_pid

```
## Hits
(none)

## Verdict
NEGATIV — Soft-Reboot exponiert kein 0x1227/0xF014 (konsistent SecureROM-Synthese)
