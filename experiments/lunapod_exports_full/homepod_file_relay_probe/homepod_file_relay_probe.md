# file_relay — com.apple.mobile.file_relay (Rekonstruktion + Live-Probe)

**Datum:** 2026-07-10  
**Zeitstempel:** `20260710_file_relay`  
**Projekt:** LunaPod_Export  
**Quellcode:** `tools/file_relay_probe.c`  
**Zieldienst:** `com.apple.mobile.file_relay`  
**Modus:** einmaliger read-only Live-Lauf; Quelle `Network`; kein Retry bei Fehler

---

## Phase 1 — Protokollrekonstruktion

### Framing

| Aspekt | Beleg | Kategorie |
|--------|-------|-----------|
| Transport | `property_list_service` über Lockdown-Socket (`SOCK_STREAM`) | öffentlich (libimobiledevice `property_list_service.c`) |
| Längenpräfix | 4 Byte Big-Endian vor Plist-Body | öffentlich (`htobe32` Send, `be32toh` Receive) |
| Wire-Layout | `[uint32_be length][plist body]` | öffentlich |
| Host-API | `AMDServiceConnectionSendMessage` / `AMDServiceConnectionReceiveMessage` | lokal (`MobileDevice.framework`, vorherige Probes) |

### Plist-Format

| Richtung | Format | Beleg | Kategorie |
|----------|--------|-------|-----------|
| Request (Sources) | XML v1.0 | libimobiledevice `property_list_service_send_xml_plist`; Probe nutzt Format `100` (`kCFPropertyListXMLFormat_v1_0`) | öffentlich + Host-Konvention |
| Response (Status/Error) | XML oder Binär (`bplist00`) | libimobiledevice `internal_plist_receive_timeout` erkennt beides | öffentlich |
| Archiv nach Ack | **kein Plist** — rohe Bytes auf demselben Socket | libimobiledevice `file_relay_request_sources_timeout` liefert `idevice_connection_t` für `idevice_connection_receive` | öffentlich |

### Request-Keys

| Key | Typ | Wert (Probe) | Beleg |
|-----|-----|--------------|-------|
| `Sources` | `array` of `string` | `["Network"]` | libimobiledevice `file_relay.c`; MobileDevice-String `Sources` (lokal) |

**Exakte Anfrage (Wire-Body, 254 Byte):**

```xml
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>Sources</key>
  <array>
    <string>Network</string>
  </array>
</dict>
</plist>
```

Vor dem Body: 4-Byte-Big-Endian-Länge `0x000000FE` (254).

### Erwartete Response (Plist-Phase)

| Feld | Wert | Bedeutung | Beleg |
|------|------|-----------|-------|
| `Status` | `"Acknowledged"` | Archiv folgt auf Socket | libimobiledevice `file_relay.c` |
| `Error` | `"InvalidSource"` | Ungültige Quelle | libimobiledevice `file_relay.c` |
| `Error` | `"StagingEmpty"` | Keine Daten für Quelle | libimobiledevice `file_relay.c` |
| `Error` | `"PermissionDenied"` | Zugriff verweigert | libimobiledevice `file_relay.c` |

MobileDevice enthält die Keys `Status`, `Error`, `Sources`, `Network` als Strings; die Werte `Acknowledged`, `InvalidSource`, `StagingEmpty`, `PermissionDenied` sind **nicht** als eigene Strings in MobileDevice belegt (nur öffentlich über libimobiledevice).

### Archivformat (nach `Acknowledged`)

| Aspekt | Wert | Beleg | Kategorie |
|--------|------|-------|-----------|
| Kompression | gzip (`\x1f\x8b`) | libimobiledevice-Dokumentation / übliche Implementierung | öffentlich |
| Innenformat | CPIO NEWC (`070701` / `070702`) | libimobiledevice `file_relay.h` („compressed CPIO archives“) | öffentlich |
| Ende | Gerät schließt Verbindung nach Übertragung | libimobiledevice `file_relay.h` | öffentlich |

### Gültige Relay-Quellen

| Quelle | libimobiledevice `file_relay.h` | MobileDevice-Strings | HomePod (AudioAccessory5,1) |
|--------|-----------------------------------|----------------------|------------------------------|
| `AppleSupport` | dokumentiert | nicht als Einzelstring | **unbekannt** |
| `Network` | dokumentiert | `Network` (lokal) | **unbekannt** (Probe: keine Antwort-Plist) |
| `VPN` | dokumentiert | nicht als Einzelstring | **unbekannt** |
| `WiFi` | dokumentiert | nicht als Einzelstring | **unbekannt** |
| `UserDatabases` | dokumentiert | nicht als Einzelstring | **unbekannt** |
| `CrashReporter` | dokumentiert | nicht als Einzelstring | **unbekannt** |
| `tmp` | dokumentiert | nicht als Einzelstring | **unbekannt** |
| `SystemConfiguration` | dokumentiert | `SystemConfiguration.plist` (lokal, Dateiname) | **unbekannt** |

### Lokal belegt (Host / MobileDevice)

- Dienstname `com.apple.mobile.file_relay`
- Plist-Keys: `Sources`, `Status`, `Error`; Quellenwort `Network`
- Fehlertexte: `Could not receive file relay response`, `Could not send file relay request`, `Could not start file relay service`, `There was an error receiving bytes from file relay`
- `AMDServiceConnectionReceiveMessage` → bei Fehler u. a. `kAMDReceiveMessageError` (MobileDevice-Strings)
- `AMDeviceSecureStartService("com.apple.mobile.file_relay")` → RC **0**, gültiger FD (Service-Sweep `20260710_161555`)

### Nur öffentlich bekannt (libimobiledevice)

- Vollständiger Handshake: Send `Sources` → Receive Status/Error-Plist → bei Ack gzip-CPIO empfangen
- Fehlersemantik der drei `Error`-Strings
- Archivtyp gzip+CPIO
- Vollständige Quellenliste (siehe Tabelle)

### HomePod-spezifisch unbekannt

- Ob `Network` (oder andere Quellen) auf tvOS/HomePod Daten bereitstellt
- Ob die Antwort-Plist-Phase auf diesem Gerät dem iOS-Muster folgt
- Warum nach erfolgreichem Send keine parsebare Antwort kam — **belegt:** Gerät schließt Socket ohne Daten (siehe Socket-Diagnose)

---

## Phase 2 — Einmaliger read-only Live-Test

### Gewählte Quelle

| Feld | Wert |
|------|------|
| Quelle | `Network` |
| Begründung | In `file_relay.h` dokumentiert; keine UserDatabases/Account-Daten; systemnahe Netzwerk-Konfiguration |

**Nicht angefordert:** `UserDatabases`, `AppleSupport`, `CrashReporter` (höheres Risiko privater Inhalte).

### Grenzen (eingehalten)

| Limit | Wert |
|-------|------|
| Max. Empfang | 10 MB |
| Timeout | 15 s |
| Versuche | 1 (kein Retry) |
| Entpacken | nur bei Ack vorgesehen; bei diesem Lauf nicht ausgeführt |
| Schließen | Socket invalidiert, Session/Disconnect/Release |

### Session-<SESSION_REDACTED>

| Schritt | Rückgabecode |
|---------|--------------|
| `AMDeviceNotificationSubscribeWithOptions` | 0 |
| `AMDeviceConnect` | 0 |
| `AMDeviceStartSession` | 0 |
| `AMDeviceSecureStartService("com.apple.mobile.file_relay")` | **0** |
| `AMDServiceConnectionSendMessage` (Sources=`Network`) | **0** |
| `AMDServiceConnectionReceiveMessage` (15000 ms) | **-402653052** (`0xE8000084`, `kAMDReceiveMessageError`) |
| Socket-Diagnose (nach fehlgeschlagenem Receive) | siehe unten |
| `AMDServiceConnectionInvalidate` + Session/Disconnect | sauber |

### Socket-Diagnose (vier Prüfpunkte)

Nach fehlgeschlagenem `AMDServiceConnectionReceiveMessage` wurde der Socket direkt ausgelesen (`diagnose_residual_socket`).

| # | Prüfpunkt | Ergebnis | Beleg (Log) |
|---|-----------|----------|-------------|
| 1 | **Gerahmte Plist-Antwort** | **Nein** | Kein Length-Prefix empfangen; `framed_plist` nicht auslösbar |
| 2 | **Rohe Socket-Bytes** | **0** | `recv_total_bytes=0`, kein `socket_raw_bytes_first_read` |
| 3 | **EOF / sofortiges Schließen** | **Ja** | `socket_eof=yes`, `socket_close_immediate=yes` |
| 4 | **Erste 32 Bytes (Hex)** | **Keine** | EOF vor erstem Byte; kein Hex-Dump möglich |

Zusatz: `socket_select_immediate=1` (Socket als lesbar gemeldet), aber `recv()` lieferte sofort **0** (Peer-Shutdown) — kein Payload auf dem Draht.

### Ergebnis

| Feld | Wert |
|------|------|
| Status (Gerät) | *nicht empfangen* |
| Error (Gerät) | *nicht empfangen* |
| Empfangene Bytes | **0** |
| Magic Bytes / Archivtyp | — |
| Dateianzahl | **0** |

**Belegte Schlussfolgerung:** Nach erfolgreichem Service-Start und Send der `Sources`-Anfrage schließt das HomePod-Gerät die Verbindung **ohne** gerahmte Plist-Antwort und **ohne** Archiv-Bytes. Ob `Network` auf diesem Gerätetyp abgelehnt wird oder der Dienst anders reagiert als auf iOS, ist damit **nicht** weiter spezifiziert.

---

## Artefakte in diesem Export

| Datei | Inhalt |
|-------|--------|
| `homepod_file_relay_probe.md` | dieser Bericht |
| `file_relay_probe.c` | Quellcode |
| `build_command.txt` | Build-Befehl |
| `live_log_redacted.txt` | bereinigtes Probe-Log (ohne UDID) |
| `filename_inventory_redacted.txt` | Dateinameninventar (leer) |

Keine Roharchive, keine Binärdateien, keine privaten Kennungen.
