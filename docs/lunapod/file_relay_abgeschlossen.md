# file_relay — abgeschlossen (negativ)

**Datum:** 2026-07-10  
**Entscheidung:** Spur file_relay über Lockdown **nicht weiter verfolgen**

---

## Getestete Sources (je ein Lauf, HomePod `AudioAccessory5,1`)

| Source | Send-RC | Response-Plist | Rohbytes | Socket |
|--------|---------|----------------|----------|--------|
| `Network` | 0 | nein | 0 | EOF sofort |
| `SystemConfiguration` | 0 | nein | 0 | `ECONNRESET` (54) |
| `CrashReporter` | 0 | nein | 0 | `ECONNRESET` (54) |

**Gemeinsam:** `AMDeviceSecureStartService` RC 0; `AMDServiceConnectionSendMessage` RC 0; `AMDServiceConnectionReceiveMessage` → `0xE8000084`; keine gerahmte Plist; kein Archiv.

## Begründung Abbruch

1. Drei unterschiedliche OSS-belegte Sources — identisches Fehlerbild (keine Nutzdaten).
2. Crash-Logs auf iOS moderner Tools nutzen `crashreportmover`/`copymobile` (AFC), nicht file_relay.
3. Weitere Source-Iterationen ohne neuen Beleg wären Retry-Sturm.

## Verbleibende Diagnose-Pfade

- `com.apple.osanalytics.logTransfer` / `logRelay` (SecureStart FAIL `0xe8000003`)
- Hardware: DFU → RP2350/usbliter8 (siehe `docs/roadmap_rp2350_rammbock.md`)
