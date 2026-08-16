# ObserveNotification — insecure_notification_proxy (Live-Probe)

**Datum:** 2026-07-10  
**Zeitstempel:** `20260710_154645`  
**Projekt:** LunaPod_Export  
**Quellcode:** `tools/notification_observe_probe.c`  
**Zieldienst (Basisname):** `com.apple.mobile.insecure_notification_proxy`  
**Modus:** einmaliger Live-Lauf; genau eine `ObserveNotification`; kein `PostNotification` / `Shutdown`; kein Retry

---

## Phase 1 — Protokollrekonstruktion (lokal belegt)

### Framing und Endianness

| Aspekt | Beleg |
|--------|-------|
| Längenpräfix | 4 Byte vor dem Plist-Body |
| Endianness | Big-Endian (`rev` in `AMDServiceConnectionSendMessage` @ `0xf7f90`; libimobiledevice `htobe32` / `be32toh` in `property_list_service.c`) |
| Wire-Layout | `[uint32_be length][plist body]` |

### Plist-Format

| Richtung | Format | Beleg |
|----------|--------|-------|
| Send (Observe) | XML v1.0 | `AMDSecureObserveNotification` übergibt `w2 = 0x64` (= 100) an `AMDServiceConnectionSendMessage` → `CFPropertyListWrite` |
| Receive | Auto-Erkennung | libimobiledevice: `bplist00`-Präfix → Binär, sonst XML; MobileDevice `CreatePropertyListFromBuffer` via `CFPropertyListCreateWithStream` |

### Dictionary-Keys und Commands

| Command-String | Richtung | Keys (belegt) | Quelle |
|----------------|----------|---------------|--------|
| `ObserveNotification` | Client → Gerät | `Command`, `Name` | `AMDSecureObserveNotification` Disassembly; libimobiledevice `notification_proxy.c` |
| `RelayNotification` | Gerät → Client | `Command`, `Name` | MobileDevice-String `RelayNotification`; libimobiledevice `np_get_notification` |
| `PostNotification` | Client → Gerät | `Command`, `Name` | `AMDSecurePostNotification`; libimobiledevice `np_post_notification` |
| `Shutdown` | Client → Gerät | `Command` | libimobiledevice `np_client_free` |
| `ProxyDeath` | Gerät → Client (Antwort auf Shutdown) | `Command` | libimobiledevice `np_client_free` / `np_get_notification` |

**In diesem Lauf nicht gesendet:** `PostNotification`, `Shutdown`.

### Exakte ObserveNotification-Struktur (Request)

```xml
<dict>
  <key>Command</key><string>ObserveNotification</string>
  <key>Name</key><string>&lt;notification-name&gt;</string>
</dict>
```

Beleg: libimobiledevice `internal_np_observe_notification`; MobileDevice `AMDSecureObserveNotification` setzt dieselben Keys.

### Erwartete RelayNotification-Struktur (Response)

```xml
<dict>
  <key>Command</key><string>RelayNotification</string>
  <key>Name</key><string>&lt;event-name&gt;</string>
</dict>
```

Beleg: libimobiledevice `np_get_notification` prüft `Command == "RelayNotification"` und liest `Name`.

### Gewählte harmlose Notification

| Feld | Wert |
|------|------|
| Name | `com.apple.mobile.lockdown.host_attached` |
| Makro | `NP_HOST_ATTACHED` |
| Quelle | libimobiledevice `notification_proxy.h` — Kategorie „Notifications that can be received (device → client)“ |
| Begründung | Verbindungs-/Zustandsnotification; kein dokumentierter Nutzdaten-Payload |

---

## Phase 2 — Einmaliger Live-Test

### Session-<SESSION_REDACTED>

| Schritt | Rückgabecode |
|---------|--------------|
| `AMDeviceNotificationSubscribeWithOptions` | 0 |
| `AMDeviceIsPaired` | 1 |
| `AMDeviceConnect` | 0 |
| `AMDeviceStartSession` | 0 |
| `AMDeviceSecureStartService` | **0** (`0x00000000`) |
| `AMDSecureObserveNotification` | **0** |
| `AMDeviceStopSession` | 0 |
| `AMDeviceDisconnect` | 0 |
| Prozess-Exit | 0 |

### Gesendete Nachricht (strukturell, ohne Rohpayload)

| Feld | Wert |
|------|------|
| API | `AMDSecureObserveNotification` |
| Framing | `4_byte_be_length_prefix_plus_plist_body` |
| Plist-Format | `xml_v1_0` |
| Body-Bytes | 321 |
| Gesamt-Bytes (inkl. Präfix) | 325 |
| Längenpräfix (hex) | `00000141` |
| Body-Magic | `xml_decl` |

### Empfang (10 s Lauschen)

| Feld | Wert |
|------|------|
| `recv_total_bytes` | 0 |
| `recv_messages` | 0 |
| Antworttyp | keine empfangen |
| Dictionary-Keys | — |
| Event-Name | — |

**Beobachtung:** `host_attached` ist eine Ereignisnotification bei Host-Anbindung. Während einer bereits laufenden Session ist das Fehlen eines sofortigen `RelayNotification` **kein Protokollfehler** — es wurde lediglich kein passendes Ereignis in den 10 s ausgelöst.

### Sonstiges (beobachtet, nicht interpretiert)

| Feld | Wert |
|------|------|
| `fd` | 10 |
| `errno_after_SecureStartService` | 60 |
| `errno_after_send` | 60 |

---

## Build

```bash
clang -o tools/notification_observe_probe tools/notification_observe_probe.c \
  /System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice \
  -framework CoreFoundation
```

Geräteauswahl: UDID von `remotectl get-property ncm-1 UniqueDeviceID` (im Log redigiert).

---

## Artefakte im ZIP

| Datei | Inhalt |
|-------|--------|
| `homepod_notification_observe_probe.md` | dieser Bericht |
| `notification_observe_probe.c` | Quellcode |
| `build_command.txt` | Build-Zeile |
| `live_log_redacted.txt` | bereinigtes stdout |

Keine Binärdatei, keine Rohpayloads, keine privaten Gerätekennungen.
