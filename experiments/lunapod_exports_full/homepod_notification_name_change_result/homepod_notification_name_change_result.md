# HomePod Notification — device_name_changed (Live-Wiederholung)

**Datum:** 2026-07-10  
**Zeitstempel:** `20260710_155907`  
**Notification:** `com.apple.mobile.lockdown.device_name_changed`  
**Quellcode:** `tools/notification_trigger_test.c` (Lauschen: 30 s)  
**Modus:** ein Live-Lauf; Observe only; kein PostNotification/Shutdown/Retry

---

## Voraussetzung (aus Phase 1)

Observe-Name lokal belegt in `AMPDevicesAgent` (`strings …/Support/AMPDevicesAgent`). Vorgesehene Benutzeraktion: einmaliger HomePod-Rename in der Home-App während des Lauschfensters.

---

## Ablauf

| Schritt | Ergebnis |
|---------|----------|
| `AMDeviceSecureStartService` | RC 0, FD 10 |
| `AMDSecureObserveNotification` | RC 0 |
| Lauschfenster | 30 s (`15:59:10.305` – `15:59:40.306`) |
| `AMDeviceStopSession` / `AMDeviceDisconnect` | RC 0 (implizit via Cleanup) |
| Prozess-Exit | 0 |

---

## Empfang

| Feld | Wert |
|------|------|
| `recv_messages` | 0 |
| `recv_total_bytes` | 0 |
| Zeitstempel letztes Event | — |
| `response_Command` | — |
| Dictionary-Keys | — |
| Event-Name (`response_Name`) | — |

Innerhalb des 30-s-Fensters wurde **kein** `RelayNotification`-Frame empfangen.

---

## Build

```bash
clang -o tools/notification_trigger_test tools/notification_trigger_test.c \
  /System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice \
  -framework CoreFoundation
```

---

## ZIP-Inhalt

| Datei | Inhalt |
|-------|--------|
| `homepod_notification_name_change_result.md` | dieser Bericht |
| `notification_trigger_test.c` | Quellcode (`kListenSec = 30`) |
| `build_command.txt` | Build-Zeile |
| `live_log_redacted.txt` | bereinigtes stdout |

Keine Binärdatei, keine Rohpayloads, keine privaten Kennungen.
