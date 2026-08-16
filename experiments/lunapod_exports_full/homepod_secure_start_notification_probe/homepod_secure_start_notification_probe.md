# AMDeviceSecureStartService — Notification-Proxy-Basename (Live-Probe)

**Datum:** 2026-07-10  
**Zeitstempel:** `20260710_153845`  
**Projekt:** LunaPod_Export  
**Quellcode:** `tools/secure_start_notification_probe.c`  
**Zieldienst (Basisname):** `com.apple.mobile.insecure_notification_proxy`  
**Modus:** einmaliger Live-Lauf; receive-only ≤3 s; keine gesendeten Nutzdaten

---

## 1. API-Signatur (nicht geraten)

| Feld | Wert |
|------|------|
| Funktion | `AMDeviceSecureStartService` |
| Signatur | `int AMDeviceSecureStartService(AMDeviceRef device, CFStringRef service, CFDictionaryRef options, void **conn_out)` |
| Quelle | `nm -gU …/MobileDevice` (`_AMDeviceSecureStartService`); gleiche Deklaration in `tools/service_key_test.c` |
| Hilfssymbole | `AMDServiceConnectionGetSocket(void *conn) -> int`; `AMDServiceConnectionInvalidate(void *conn)` |
| Options | `NULL` (kein `SkipAppendServiceName`) |
| **Nicht** aufgerufen | `AMDeviceStartService`, direkter `.shim.remote`-Name, `ObserveNotification`, `PostNotification`, Shutdown |

---

## 2. Build

```bash
clang -o tools/secure_start_notification_probe tools/secure_start_notification_probe.c \
  /System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice \
  -framework CoreFoundation
```

Geräteauswahl: UDID von `remotectl get-property ncm-1 UniqueDeviceID` (im Log redigiert).

```bash
./tools/secure_start_notification_probe "<UDID>"
```

---

## 3. Session-<SESSION_REDACTED>

| Schritt | Rückgabecode / Wert |
|---------|---------------------|
| `AMDeviceNotificationSubscribeWithOptions` | 0 |
| `INTERFACE_TYPE` | 1 |
| `AMDeviceIsPaired` | 1 |
| `AMDeviceConnect` | 0 |
| `AMDeviceStartSession` | 0 |
| `ProductType` | `AudioAccessory5,1` |
| `AMDeviceSecureStartService` | **0** (`0x00000000`) |
| `errno` nach SecureStartService | 0 |
| `AMDeviceStopSession` | 0 |
| `AMDeviceDisconnect` | 0 |
| Prozess-Exit | 0 |

---

## 4. Service- / Socket-Ergebnis

| Feld | Wert |
|------|------|
| `service_object_present` | ja |
| `fd_present` | ja |
| `fd` | 10 |
| `socket_so_type` | 1 (`SOCK_STREAM`) |
| `socket_local_family` | `AF_INET6` |
| `socket_peer_family` | `AF_INET6` |
| Empfang innerhalb 3 s | nein (`recv_bytes` 0) |
| Magic / Framing | keins (`magic_structural none`) |
| `close_rc` | 0 |
| `service_invalidated` | ja |
| Nutzdaten gesendet | nein |

---

## 5. Basisname vs. Shim/RSD-Erkennung

| Feld | Wert |
|------|------|
| Übergebener Basisname | `com.apple.mobile.insecure_notification_proxy` |
| `resolved_service_name` (gelesen @ `conn+0x28`, Disassembly `AMDServiceConnectionSetServiceName` `0xf7a1c`) | `com.apple.mobile.insecure_notification_proxy` |
| `shim_suffix_observed` | **nein** (kein `.shim.remote` in diesem Feld) |
| `_AMDeviceIsBackedByRSD` via `dlsym` | nicht verfügbar |
| `rsd_shim_path_expected` | nicht bestimmbar |

**Belegte Einordnung (ohne Spekulation):**

- Der Aufruf mit **Basisnamen** (ohne `.remote`, ohne `.shim.remote`) lieferte **RC=0** und einen **gültigen Stream-Socket** (FD 10).
- Frühere Probeläufe im Projekt mit Suffix **`.remote`** (`service_key_test`, Zeitstempel `20260710_142721`) endeten mit **`-402653181` (`0xe8000003`)** ohne Socket.
- Ob intern der in der Static Analysis beschriebene `.shim.remote`-Pfad in `AMDeviceSecureStartService` ausgelöst wurde, ist aus diesem Lauf **nicht direkt beobachtbar**: das Connection-Feld @ `+0x28` enthält den Basisnamen; `_AMDeviceIsBackedByRSD` war nicht abfragbar.

---

## 6. Fehlerfall

Nicht eingetreten (`AMDeviceSecureStartService` = 0). Kein alternativer API-Versuch, kein direkter Shim-Aufruf.

---

## 7. Artefakte im ZIP

| Datei | Inhalt |
|-------|--------|
| `homepod_secure_start_notification_probe.md` | dieser Bericht |
| `secure_start_notification_probe.c` | Quellcode |
| `build_command.txt` | Build-Zeile |
| `live_log_redacted.txt` | bereinigtes stdout (keine UDID) |

Keine Binärdatei, keine Payloads, keine privaten Gerätekennungen.
