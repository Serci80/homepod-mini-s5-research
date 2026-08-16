# Crashlog-Zusammenfassung — put_into_dfu_once Preflight

**Zeitraum:** 2026-07-11 20:12–20:16 (lokale Zeit)  
**Ursache:** `AMRestorableDeviceCreateFromAMDevice` → SIGSEGV in MobileDevice @ offset +36  
**Fix:** Pfad entfernt; Restorable nur via `AMRestorableDeviceRegisterForNotifications`

## Gesicherte Reports

| Datei | Zeit |
|-------|------|
| put_into_dfu_once-2026-07-11-201249.ips | 20:12 |
| put_into_dfu_once-2026-07-11-201314.ips | 20:13 |
| put_into_dfu_once-2026-07-11-201325.ips | 20:13 |
| put_into_dfu_once-2026-07-11-201602.ips | 20:16 |

## Stack (201602.ips, faulting thread)

```
AMRestorableDeviceCreateFromAMDevice+36  (MobileDevice)
create_restorable_from_amdevice+60       (put_into_dfu_once — entfernt)
main+672
```

**Exception:** `EXC_BAD_ACCESS` @ `0x28` (NULL-Pointer-Deref in CreateFromAMDevice)

## Nach Fix (notifications-only, 18:21Z)

- Kein weiterer Crash
- Preflight exit `0`
