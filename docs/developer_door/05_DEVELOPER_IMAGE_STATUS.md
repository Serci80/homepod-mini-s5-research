# 05 — Developer Image Status / LookupImage

## LookupImage(ImageType=Developer)

```
QUERY_BEGIN LookupImage_Developer
send_rc 0
response_Status Complete
response_key Status
response_key ImageSignature
QUERY_END
```

Stufe: **BESTÄTIGT** (Antwortinhalt)

## Bedeutung von Status=Complete

| Mögliche Lesart | Bewertung |
|-----------------|-----------|
| Lookup-Kommando erfolgreich abgeschlossen | **BESTÄTIGT** (wörtliche Antwort) |
| ImageSignature vorhanden/geliefert | **BESTÄTIGT** (Key in Antwort; Rohbytes in Summary-Logs typisch nicht voll ausgedruckt) |
| Image ist aktiv im System gemountet | **OFFEN / nicht belegt** |
| DDI LaunchDaemons laufen | **WIDERLEGT** durch `ddiServicesAvailable: false` |

## Parallel: CoreDevice ddiServices

```
Showing current state of the developer disk image content on device, without updating or mounting it.
Acquired tunnel connection to device.
Acquired usage assertion.
Developer Disk image Services are not enabled on <device>.
```

Und Details: `ddiServicesAvailable: false`.

## Host-Seite

`host_ddi_verdict.txt`: `CONCLUSION_CODE TOOLS_OK_INPUT_MISSING` — kein `audioOS_DDI` / kein Manifest-Tuple für Board `0x22` / Chip `0x8006` auf dem Host.

Xcode/CoreDevice Auto-Mount: `0xe800010f` MissingVariant (boardID 34, chipID 32774) — **BESTÄTIGT** in Trace-Analyse.
