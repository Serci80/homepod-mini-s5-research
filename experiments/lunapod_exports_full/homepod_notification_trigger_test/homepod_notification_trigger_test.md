# HomePod Notification Trigger Test

**Datum:** 2026-07-10  
**Zeitstempel:** `20260710_155536`  
**Projekt:** LunaPod_Export  
**Quellcode:** `tools/notification_trigger_test.c`  
**Modus:** einmaliger Live-Lauf; eine ObserveNotification; 20 s Lauschen; kein PostNotification/Shutdown/Retry

---

## Phase 1 — Lokale Recherche

### Durchsuchte Quellen

| Quelle | Pfad | Ergebnis für Observe-Namen |
|--------|------|----------------------------|
| MobileDevice | `…/MobileDevice.framework/…/MobileDevice` | Keine Audio/Volume/Sleep/Netz-Observe-Namen |
| AMPDevicesAgent | `…/AMPDevices.framework/…/Support/AMPDevicesAgent` | **Lockdown-Status-Notifications** (s. unten) |
| AMPDeviceDiscoveryAgent | `…/Support/AMPDeviceDiscoveryAgent` | `device_name_changed` |
| RemoteServiceDiscovery | `Versions/A/` | Kein ausführbares Binary |
| CoreDevice | — | Auf diesem Host nicht vorhanden |
| remotectl / devicectl | `/usr/libexec/remotectl`, `/usr/bin/devicectl` | Keine passenden `com.apple.mobile.lockdown.*`-Observe-Strings |

### Gesuchte Kategorien — Ergebnis

| Kategorie | Lokal belegter Observe-Name? |
|-----------|------------------------------|
| Audio-Wiedergabe Start/Stop | **Nein** |
| Lautstärkeänderung | **Nein** |
| Sleep/Wake | **Nein** (nur Discovery-Logtexte in MobileDevice, keine Notification-Namen) |
| Netzstatus | **Nein** |
| Geräte-/Medienstatus (Lockdown) | **Ja** — siehe AMPDevicesAgent |

### In AMPDevicesAgent belegte Kandidaten

Quelle: `strings …/AMPDevicesAgent` (auch `logs/raw/20260710_135247_strings_ampdevices_lockdown.txt`)

| Notification | Kategorie | Kontrollierbar? |
|--------------|-----------|-----------------|
| `com.apple.mobile.lockdown.device_name_changed` | Gerätestatus | Ja — Rename in Home-App |
| `com.apple.mobile.lockdown.disk_usage_changed` | Gerätestatus | Nein (nicht in 20 s auslösbar) |
| `com.apple.mobile.lockdown.activation_state` | Gerätestatus | Nein |
| `com.apple.itunes-client.syncCancelRequest` | Sync | Nein (Sync erforderlich) |

### Auswahl

**`com.apple.mobile.lockdown.device_name_changed`**

- Lokal belegt in `AMPDevicesAgent` und `AMPDeviceDiscoveryAgent`
- Nur lesend (Observe); Relay liefert nur `Command`/`Name`, kein dokumentierter privater Payload
- Vorgesehene Benutzeraktion: **Home-App → HomePod-Einstellungen → Namen einmal ändern und speichern**

Audio/Volume/Musik-Start wurden **nicht** gewählt — dafür existiert in den durchsuchten lokalen Frameworks kein Observe-Name für `notification_proxy`.

---

## Phase 2 — Einmaliger Live-Test

### Session

| Schritt | RC |
|---------|-----|
| `AMDeviceSecureStartService` | 0 |
| `AMDSecureObserveNotification` | 0 |
| `fd` | 10 |
| Cleanup (StopSession/Disconnect) | 0 |
| Exit | 0 |

### Zeitfenster

| Ereignis | Zeitstempel |
|----------|-------------|
| Observe gesendet | `2026-07-10T15:55:37.904` |
| Lauschen Start | `2026-07-10T15:55:37.905` |
| Lauschen Ende | `2026-07-10T15:55:57.908` |
| Dauer | 20 s |

### Empfang

| Feld | Wert |
|------|------|
| `recv_messages` | 0 |
| `recv_total_bytes` | 0 |
| Event-Name | — |
| Dictionary-Keys | — |

**Beobachtung:** Während des automatisierten 20-s-Fensters wurde die definierte Benutzeraktion (Rename) nicht ausgeführt. Observe-Registrierung war erfolgreich (`observe_send_rc=0`); ohne auslösendes Ereignis ist `recv_messages=0` konsistent.

### Nicht ausgeführt

PostNotification, Shutdown, zweiter Versuch, weitere Observe-Registrierungen.

---

## Build

```bash
clang -o tools/notification_trigger_test tools/notification_trigger_test.c \
  /System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice \
  -framework CoreFoundation
```

---

## Artefakte im ZIP

| Datei | Inhalt |
|-------|--------|
| `homepod_notification_trigger_test.md` | dieser Bericht |
| `notification_trigger_test.c` | Quellcode |
| `build_command.txt` | Build-Zeile |
| `live_log_redacted.txt` | bereinigtes stdout |

Keine Binärdatei, keine Rohpayloads, keine privaten Kennungen.
