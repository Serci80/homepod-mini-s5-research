# Service Key Test — HomePod <REDACTED_NAME> (kontrolliert, receive-only)

**Datum:** 2026-07-10  
**Projekt:** LunaPod_Export  
**Zeitstempel:** `20260710_142721`  
**Gerät:** AudioAccessory5,1 / <REDACTED_NAME> (gepaart)  
**Quellcode:** `tools/service_key_test.c`  
**Modus:** pro Dienst einzeln Connect → StartSession → StartService → ≤3 s Empfang → close → StopSession → Disconnect; **keine** gesendeten Nutzdaten

---

## Phase 1 — lokale Analyse (belegt)

### 1.1 Treffer exakter / verwandter Service-Namen

| Service-Name | Exakter String-Fund | Pfad |
|--------------|---------------------|------|
| `com.apple.mobile.lockdown.remote.untrusted` | ja | `/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice` |
| `com.apple.mobile.lockdown.remote.trusted` | ja (Variante) | dieselbe `MobileDevice`-Binary |
| `com.apple.mobile.insecure_notification_proxy.remote` | **nein** in durchsuchten Host-Binaries | — |
| `com.apple.mobile.insecure_notification_proxy` | ja (ohne `.remote`) | `MobileDevice`; auch `/usr/libexec/remoted` |
| `com.apple.mobile.notification_proxy` | ja | `MobileDevice`, `CoreDevice`, `AMPDevicesAgent` |
| `com.apple.internal.dt.coredevice.untrusted.tunnelservice` | ja | `RemotePairingDevice.framework`; auch `remoted` |
| `com.apple.osanalytics.logTransfer` | **nein** in `OSAnalytics` / `OSAnalyticsPrivate` / `remoted` (dieser Lauf) | — |

Logs: `logs/raw/20260710_142721_phase1_hits.txt`, `*_phase1_variants.txt`, `*_rp_tunnelservice_exact.txt`.

### 1.2 StartService-API (Symbole)

Datei: `MobileDevice` — `nm -gU`:

| Symbol | Beleg |
|--------|-------|
| `_AMDeviceStartService` | vorhanden |
| `_AMDeviceStartServiceWithOptions` | vorhanden |
| `_AMDeviceSecureStartService` | vorhanden |
| `_AMDServiceConnectionGetSocket` / `Receive` / `Invalidate` | vorhanden |

Protokollstring `StartService` in `MobileDevice` (Lockdown-Request-Name). Zusätzlich Strings `RSDCheckin`, `Checkin*`, `Service`, `ProtocolVersion`.

### 1.3 Erwartetes Protokoll / Client-Framework (nur belegte Hinweise)

| Service | Erwartetes Protokoll (belegt) | Client-Framework (belegt) | Sendet Server zuerst? | Harmlose Read-only-Abfrage (lokal belegt) |
|---------|-------------------------------|---------------------------|------------------------|-------------------------------------------|
| lockdown.remote.untrusted | Lockdown über Remote-Pfad; Request-String `StartService` / Session bereits für GetValue genutzt | `MobileDevice` | **nicht ermittelt** aus Host-Strings allein | GetValue (bereits separat belegt); in diesem Auftrag **keine** weiteren Requests gesendet |
| insecure_notification_proxy.remote | Host kennt `com.apple.mobile.insecure_notification_proxy` und `notification_proxy`; APIs `ObserveNotification` / `PostNotification` / `RelayNotification` in `MobileDevice` | `MobileDevice` (+ `notification_proxy` in CoreDevice/AMP) | **nicht ermittelt** | `ObserveNotification` als API-Name belegt — **nicht** in diesem Lauf gesendet |
| tunnelservice | Tunnel-/Handshake-Strings in `RemotePairingDevice` (`Client unable to send tunnel handshake request`, `StartTunnelResponse`, `RemotePairingDeviceTunnelServiceConnection`) | `RemotePairingDevice` | Handshake-Strings implizieren Client-Request — **ob Server ohne Request sendet: nicht ermittelt** | Tunnelaufbau in diesem Auftrag **verboten**; keine Handshake-Nutzdaten gesendet |
| logTransfer | RSD-Metadaten zuvor: `UsesRemoteXPC true`, lokaler Port `54059` (`docs/homepod_remotectl_inventory.md`) | Host-String `logTransfer` in durchsuchten Frameworks **nicht** gefunden | **nicht ermittelt** | dokumentierte Capabilities-Abfrage lokal **nicht** gefunden |

### 1.4 RSD-Metadaten (früherer lesender `remotectl dumpstate`, nicht dieser StartService-Lauf)

| Service | ServiceVersion | UsesRemoteXPC |
|---------|----------------|---------------|
| lockdown.remote.untrusted | 1 | false |
| insecure_notification_proxy.remote | 1 | true |
| tunnelservice | 2 | true |
| logTransfer | — | true |

---

## Phase 2 — Live-Probe (receive-only)

Gemeinsam für alle vier Läufe:

| Schritt | Ergebnis |
|---------|----------|
| Subscribe / Connect / StartSession | 0 / 0 / 0 |
| ProductType | `AudioAccessory5,1` |
| Nutzdaten gesendet | nein |
| Abort (Shell/Token/Datei/Änderung) | nein ausgelöst |

Fehlercode bei allen `AMDeviceStartService` / `AMDeviceSecureStartService`: **`-402653181`** (`0xe8000003`). Symbolischer `kAMD*`-Name in diesem Lauf **nicht eindeutig** der Host-Binary zugeordnet.

### 2.1 `com.apple.mobile.lockdown.remote.untrusted`

| Feld | Wert |
|------|------|
| StartService erfolgreich | nein |
| Fehlercode | `-402653181` (`0xe8000003`) |
| Port/Verbindungsart | none |
| Server sendet zuerst | n/a (kein Socket) |
| empfangene Bytes | 0 |
| Magic / Plist-Kopf | n/a |
| sauber geschlossen | n/a |
| nächste harmlose Abfrage | Lockdown-GetValue bereits separat validiert; kein zusätzlicher StartService-Request |

### 2.2 `com.apple.mobile.insecure_notification_proxy.remote`

| Feld | Wert |
|------|------|
| StartService erfolgreich | nein |
| Fehlercode | `-402653181` (`0xe8000003`) |
| Port/Verbindungsart | none |
| Server sendet zuerst | n/a |
| empfangene Bytes | 0 |
| Magic / Plist-Kopf | n/a |
| sauber geschlossen | n/a |
| nächste harmlose Abfrage | `ObserveNotification` (API-String in MobileDevice) — nicht gesendet |

### 2.3 `com.apple.internal.dt.coredevice.untrusted.tunnelservice`

| Feld | Wert |
|------|------|
| StartService erfolgreich | nein |
| Fehlercode | `-402653181` (`0xe8000003`) |
| Port/Verbindungsart | none |
| Server sendet zuerst | n/a |
| empfangene Bytes | 0 |
| Magic / Plist-Kopf | n/a |
| sauber geschlossen | n/a |
| nächste harmlose Abfrage | nicht ausgeführt (Tunnelaufbau verboten) |

### 2.4 `com.apple.osanalytics.logTransfer`

| Feld | Wert |
|------|------|
| StartService erfolgreich | nein |
| Fehlercode | `-402653181` (`0xe8000003`) |
| Port/Verbindungsart | none |
| Server sendet zuerst | n/a |
| empfangene Bytes | 0 |
| Magic / Plist-Kopf | n/a |
| sauber geschlossen | n/a |
| nächste harmlose Abfrage | nicht ermittelt (kein lokaler Capabilities-String) |

---

## Nicht ermittelt

- Ob `0xe8000003` exakt `kAMDNoResourcesError` / anderer `kAMD*`-Code ist
- Ob RSD-Dienste über `AMDeviceStartService` auf diesem Gerätspfad überhaupt startbar sind
- Server-First-Verhalten der vier Dienste (kein Socket erhalten)
- Inhalt etwaiger Begrüßungsbytes

## Nicht ausgeführt

- Netcat / Relay / SSH / Shell  
- Tunnel-Handshake / Tunnelaufbau  
- Dateiübertragung  
- SetValue / RemoveValue / Pairing-Änderung / Reboot / Restore  
- Senden von ObserveNotification oder anderen Service-Requests  

---

## Export

`exports/homepod_service_key_test.zip`: Bericht, `service_key_test.c`, geschwärzte Logs; keine Binärdatei; keine privaten Payloads (keine Empfangsdaten).
