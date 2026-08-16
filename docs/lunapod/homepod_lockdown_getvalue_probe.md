# Lockdown GetValue-Probe — Analyse und Stopp vor Service-Session

**Datum:** 2026-07-10  
**Projekt:** LunaPod_Export  
**Zeitstempel der Logs:** `20260710_135856`  
**RSD-Gerät:** `ncm-1`  
**CoreDevice:** `<REDACTED_NAME>` — `available (paired)`  
**Zielservice:** `com.apple.mobile.lockdown.remote.untrusted`

---

## 1. Ergebnis

Eine echte Lockdown-`GetValue`-Abfrage über den sichtbaren untrusted-Lockdown-Pfad erfordert zwingend eine **neue Verbindung/Session** zum Service `com.apple.mobile.lockdown.remote.untrusted`.

Nach Regel 5: **nicht ausgeführt**, erforderlicher Aufruf dokumentiert, **gestoppt**.

**Tatsächlich über Lockdown GetValue gelesen:** nichts.

---

## 2. Lokale Werkzeug-/API-Analyse

### 2.1 `devicectl` (bevorzugt geprüft)

| Kandidat | Hilfe-Befund | Einordnung |
|----------|--------------|------------|
| `devicectl list devices` | listet CoreDevice-Zustand | rein lesend; **kein** Lockdown-GetValue |
| `devicectl device info details` | „may involve connecting to the device and accessing DDI services“ | kein reines GetValue; kann DDI-/Geräteverbindung öffnen → **nicht ausgeführt** |
| übrige `device info *` | apps/files/processes/ddiServices/… | Geräteinteraktion / ggf. Services → **nicht ausgeführt** |
| `manage pair` / `unpair` | ändert Pairing | verboten → **nicht ausgeführt** |

Es gibt **keinen** `devicectl`-Unterbefehl, dessen Hilfe eine reine Lockdown-`GetValue`-Abfrage beschreibt.

### 2.2 Vorhandene MobileDevice-/CoreDevice-/RSD-Werkzeuge

| Werkzeug | Befund |
|----------|--------|
| `remotectl get-property <device> <property>` | liest **RSD-Properties** (lokal bekannter Gerätestatus); **kein** Lockdown-Protokoll-`GetValue` |
| `remotectl get-property <device> <service> <property>` | Usage erlaubt optionalen Service-Namen → würde Service-Pfad ansprechen → **nicht ausgeführt** |
| `remotectl netcat` / `relay` | öffnet Service-Session → verboten |
| `ideviceinfo` / libimobiledevice | auf dem Host **nicht** installiert |
| `MobileDevice.framework` Headers | **keine** Headers unter `…/MobileDevice.framework/…/Headers` |
| Exportierte Symbole | `_AMDeviceCopyValue`, `_AMDeviceCopyValueWithError`, `_AMDeviceConnect`, `_AMDeviceStartSession`, `_AMDeviceStartService`, `_AMDeviceIsPaired`, `_AMDeviceValidatePairing` |
| Protokollstring in `MobileDevice` | `GetValue` (exakt) |
| Service-String in `MobileDevice` | `com.apple.mobile.lockdown.remote.untrusted` |
| `RemotePairingDevice` | Selector-String `getValueWithDomain:key:`; Lockdown-Service-Namen-Symbol vorhanden; kein öffentliches CLI |

### 2.3 Kleines lokales Testprogramm

Nicht erzeugt und nicht ausgeführt.

Begründung: Jeder Aufruf von `AMDeviceCopyValue` / `AMDeviceCopyValueWithError` setzt laut Host-API-Kette typischerweise `AMDeviceConnect` und `AMDeviceStartSession` voraus; für RSD-Geräte führt das zur Session gegen `com.apple.mobile.lockdown.remote.untrusted`. Das wäre Regel 5.

---

## 3. Erforderlicher Aufruf für Lockdown GetValue (nicht ausgeführt)

Minimal nötige Host-Kette (aus exportierten Symbolen / Protokollstrings; **nicht gestartet**):

1. Gerät über MobileDevice/RSD referenzieren (bereits als paired sichtbar).
2. `AMDeviceConnect` — Verbindung zum Gerät.
3. Session mit Lockdown: `AMDeviceStartSession` (sendet u. a. `StartSession` an Lockdown; öffnet damit die Lockdown-Service-Session).
4. Für jede erlaubte Property: `AMDeviceCopyValue` / `AMDeviceCopyValueWithError` mit Domain `NULL` (globale Domain) und Key ∈ erlaubter Liste — Protokollrequest `GetValue`.
5. `AMDeviceStopSession`, `AMDeviceDisconnect`.

**Nicht** Bestandteil einer reinen GetValue-Probe (und verboten): `AMDeviceStartService` / `AMDeviceSecureStartService` für andere Dienste; `Pair`/`Unpair`; `SetValue`/`RemoveValue`; `remotectl netcat|relay`; Tunnel.

Äquivalent über RSD-CLI (ebenfalls **nicht ausgeführt**, weil Service-Session):

```text
remotectl get-property ncm-1 com.apple.mobile.lockdown.remote.untrusted <Property>
remotectl netcat ncm-device ncm-1 com.apple.mobile.lockdown.remote.untrusted
```

---

## 4. Bereits aus CoreDevice / RSD bekannt

### 4.1 Pairing / Lockdown-Flags (Snapshot dieses Laufs)

| Quelle | Wert |
|--------|------|
| `devicectl list devices` | `<REDACTED_NAME>` — `available (paired)`, Model `AudioAccessory5,1` |
| RSD (zuvor / unverändert relevant) | `DeviceSupportsLockdown=true`, `SensitivePropertiesVisible=true` |
| RSD-Service | `com.apple.mobile.lockdown.remote.untrusted` (Version 1, UsesRemoteXPC false) |

### 4.2 Erlaubte Keys als **RSD**-Properties (`remotectl get-property` ohne Service)

Dies ist **kein** Lockdown-`GetValue`.

| Erlaubter Key | RSD-Ergebnis | Exit |
|---------------|--------------|------|
| ProductType | `AudioAccessory5,1` | 0 |
| BuildVersion | `23L471` | 0 |
| DeviceClass | `AudioAccessory` | 0 |
| BoardId | `34` | 0 |
| ChipID | `32774` | 0 |
| HardwareModel | RSD-Key heißt `HWModel` → `B520AP` (Key `HardwareModel` fehlt) | 66 für `HardwareModel` |
| ProductVersion | nicht als RSD-Property; nahe: `OSVersion=26.5` | 66 für `ProductVersion` |
| PasswordProtected | keine solche RSD-Property | 66 |
| DeviceName | keine solche RSD-Property | 66 |
| ProtocolVersion | keine solche RSD-Property | 66 |

Fehlertext bei fehlenden Keys: `remotectl: No such property "<Name>" on ncm-1`.

---

## 5. Tatsächlich über Lockdown GetValue gelesen

| Property | Wert |
|----------|------|
| *(keine)* | — |

---

## 6. Nicht ausgeführt

| Aktion | Grund |
|--------|-------|
| Lockdown-`GetValue` via `AMDeviceCopyValue*` | erfordert neue Lockdown-Service-Session (Regel 5) |
| `remotectl get-property … lockdown.remote.untrusted …` | Service-Argument → Service-Session |
| `remotectl netcat` / `relay` auf Lockdown | Service-Session / verboten |
| `devicectl device info details` (und andere `device info *`) | Hilfe: Geräte-/DDI-Verbindung möglich; kein reines GetValue |
| `manage pair` / `unpair` | Pairing-Änderung verboten |
| `StartService` für andere Dienste | verboten |
| Eigenes Testprogramm | würde dieselbe Session-Kette brauchen |
| Tunnel / Shell / Dateiübertragung / SetValue / RemoveValue | verboten |

---

## 7. Fehlgeschlagen

Keine Lockdown-`GetValue`-Fehlschläge — die Abfrage wurde nicht gestartet.

RSD-`get-property` Exit 66 nur für Keys, die **keine** RSD-Properties sind (siehe §4.2); das sind keine Lockdown-Fehler.

---

## 8. Ausgeführte Befehle (nur Analyse / RSD-Lesen)

```bash
/usr/bin/devicectl help device info
/usr/bin/devicectl help device info details
/usr/bin/devicectl list devices
/usr/libexec/remotectl list
/usr/libexec/remotectl get-property ncm-1 ProductType
/usr/libexec/remotectl get-property ncm-1 BuildVersion
/usr/libexec/remotectl get-property ncm-1 DeviceClass
/usr/libexec/remotectl get-property ncm-1 HWModel
/usr/libexec/remotectl get-property ncm-1 BoardId
/usr/libexec/remotectl get-property ncm-1 ChipID
/usr/libexec/remotectl get-property ncm-1 OSVersion
/usr/libexec/remotectl get-property ncm-1 ProductVersion    # Exit 66
/usr/libexec/remotectl get-property ncm-1 HardwareModel    # Exit 66
/usr/libexec/remotectl get-property ncm-1 PasswordProtected # Exit 66
/usr/libexec/remotectl get-property ncm-1 DeviceName       # Exit 66
/usr/libexec/remotectl get-property ncm-1 ProtocolVersion  # Exit 66
# plus strings/nm/ls auf Host-Frameworks (lokal)
```

---

## 9. Logs / Schwärzung

- Roh: `logs/raw/20260710_135856_*`
- Export: `exports/homepod_lockdown_getvalue_probe.zip` (Bericht + geschwärzte Logs; kein eigener Quellcode; keine Binärdateien)

Geschwärzt falls vorhanden: Serial/ECID/UDID/MAC/Keys. In diesem Lauf enthielten die exportierten Logs keine solchen Felder.
