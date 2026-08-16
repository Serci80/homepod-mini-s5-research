# Service Catalog — HomePod mini Phase 2

**Erzeugt:** 20260710_155722 (UTC)
**Logs:** `/Users/<USER>/Desktop/LunaPod_Export/logs/phase2/20260710_155722`
**Methode:** `remotectl dumpstate`, `dump-local-ports`, `AMDeviceSecureStartService` (read-only)
**Constraints:** keine Firmware, kein Restore, kein Pairing-Change

---

## Lockdown (Session-Ebene, kein benannter Remote-Service)

| Feld | Wert | Quelle |
|------|------|--------|
| Transport | USB-Mux (`usbmuxd`) + gepairte Session | `lockdown_getvalue_live` |
| `AMDeviceConnect` / `StartSession` | RC 0 | `20260710_140428` |
| `AMDeviceCopyValue` | RC 0 (10 Keys) | `homepod_lockdown_getvalue_live.md` |
| SecureStart | n/a (Session ≠ Service-Start) | — |

## Gerät `ncm-1` (RSD / CoreDevice)

| Feld | Wert |
|------|------|
| Typ | `ncm-device` |
| Transport NCM | `en12` (InterfaceIndex 22) |
| Messaging Protocol Version | 7 |
| Encrypted RemoteXPC | disabled |
| CoreDevice | `<REDACTED_NAME>` · `available (paired)` |

## Dienst-Tabelle

| Dienst | Version | Transport | Port | SecureStart | Verbindung | Antwort (idle recv) | Sitzung | Besonderheiten |
|--------|---------|-----------|------|-------------|------------|---------------------|---------|----------------|
| `com.apple.internal.dt.coredevice.untrusted.tunnelservice` | 2 | RSD/NCM (UsesRemoteXPC=true) | — | -402653181 | nein | 0 Bytes (Timeout/kein Server-First) / n/a | pro Dienst neuer SecureStart; nach Invalidate geschlossen | RSD-Name; SecureStart 0xe8000003 |
| `com.apple.mobile.file_relay` | — | USB-Mux (klassischer `com.apple.mobile.*` Name) | — | 0 | ja | EOF_immediate / n/a | pro Dienst neuer SecureStart; nach Invalidate geschlossen | Protokoll-Tests: EOF/ECONNRESET — siehe bug_findings.md |
| `com.apple.mobile.heartbeat` | — | USB-Mux (klassischer `com.apple.mobile.*` Name) | — | 0 | ja | EOF_immediate / n/a | pro Dienst neuer SecureStart; nach Invalidate geschlossen | — |
| `com.apple.mobile.house_arrest` | — | USB-Mux (klassischer `com.apple.mobile.*` Name) | — | 0 | ja | EOF_immediate / n/a | pro Dienst neuer SecureStart; nach Invalidate geschlossen | — |
| `com.apple.mobile.insecure_notification_proxy` | — | USB-Mux (klassischer `com.apple.mobile.*` Name) | — | 0 | ja | EOF_immediate / n/a | pro Dienst neuer SecureStart; nach Invalidate geschlossen | — |
| `com.apple.mobile.insecure_notification_proxy.remote` | 1 | RSD/NCM (UsesRemoteXPC=true) | — | -402653181 | nein | 0 Bytes (Timeout/kein Server-First) / n/a | pro Dienst neuer SecureStart; nach Invalidate geschlossen | RSD-Name; SecureStart 0xe8000003 |
| `com.apple.mobile.insecure_notification_proxy.shim.remote` | nicht in dumpstate-Zeile | RSD/NCM (UsesRemoteXPC=false) | — | -402653181 | nein | 0 Bytes (Timeout/kein Server-First) / n/a | pro Dienst neuer SecureStart; nach Invalidate geschlossen | RSD-Name; SecureStart 0xe8000003 |
| `com.apple.mobile.ldwatch` | — | USB-Mux (klassischer `com.apple.mobile.*` Name) | — | -402653181 | nein | 0 Bytes (Timeout/kein Server-First) / n/a | pro Dienst neuer SecureStart; nach Invalidate geschlossen | SecureStart 0xe8000003 |
| `com.apple.mobile.lockdown.remote.untrusted` | 1 | RSD/NCM (UsesRemoteXPC=false) | — | -402653181 | nein | 0 Bytes (Timeout/kein Server-First) / n/a | pro Dienst neuer SecureStart; nach Invalidate geschlossen | RSD-Name; SecureStart 0xe8000003 |
| `com.apple.mobile.mobile_image_mounter` | — | USB-Mux (klassischer `com.apple.mobile.*` Name) | — | 0 | ja | EOF_immediate / n/a | pro Dienst neuer SecureStart; nach Invalidate geschlossen | — |
| `com.apple.mobile.notification_proxy` | — | USB-Mux (klassischer `com.apple.mobile.*` Name) | — | 0 | ja | EOF_immediate / n/a | pro Dienst neuer SecureStart; nach Invalidate geschlossen | — |
| `com.apple.mobile.restored` | — | USB-Mux (klassischer `com.apple.mobile.*` Name) | — | -402653181 | nein | 0 Bytes (Timeout/kein Server-First) / n/a | pro Dienst neuer SecureStart; nach Invalidate geschlossen | SecureStart 0xe8000003 |
| `com.apple.osanalytics.logRelay` | nicht in dumpstate-Zeile | RSD/NCM (UsesRemoteXPC=nicht ermittelt) | 59987 | -402653181 | nein | 0 Bytes (Timeout/kein Server-First) / n/a | pro Dienst neuer SecureStart; nach Invalidate geschlossen | RSD-Name; SecureStart 0xe8000003 |
| `com.apple.osanalytics.logTransfer` | nicht in dumpstate-Zeile | RSD/NCM (UsesRemoteXPC=true) | 59986 | -402653181 | nein | 0 Bytes (Timeout/kein Server-First) / n/a | pro Dienst neuer SecureStart; nach Invalidate geschlossen | RSD-Name; SecureStart 0xe8000003 |

---

## Nicht als Remote-Service auf `ncm-1` gelistet

Klassische Mux-Dienste (`file_relay`, `heartbeat`, …) erscheinen in `remotectl dumpstate` **nicht**; erreichbar nur über `AMDeviceSecureStartService` mit Basisnamen.

## Quellen

- `/Users/<USER>/Desktop/LunaPod_Export/logs/phase2/20260710_155722/remotectl_dumpstate.txt`
- `/Users/<USER>/Desktop/LunaPod_Export/logs/phase2/20260710_155722/remotectl_dump_local_ports.json`
- `/Users/<USER>/Desktop/LunaPod_Export/logs/phase2/20260710_155722/protocol_fingerprint.stdout.txt`
- `logs/raw/20260710_161555_secure_start_service_sweep.stdout.txt`
- `docs/homepod_remotectl_inventory.md`
- `docs/homepod_lockdown_getvalue_live.md`
