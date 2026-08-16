# file_relay Source-Inventar

**Datum:** 2026-07-10  
**Methode:** `strings` auf lokale Apple-Binaries; libimobiledevice; pymobiledevice3

---

## Legende Belegklassen

| Klasse | Bedeutung |
|--------|-----------|
| **A** | Lokal im Apple-Code als exakter Source-Name oder direkter Bezug |
| **O** | Nur seriöse Open-Source-Clients (libimobiledevice, pymobiledevice3) |
| **V** | Nur vermutet / nicht als Source-String belegt |

## Legende HomePod/audioOS

| Stufe | Bedeutung |
|-------|-----------|
| **hoch** | Dienst startet auf HomePod (RC 0) |
| **mittel** | Source-Name in OSS; Live-Verhalten auf HomePod ungetestet oder einmal negativ |
| **unbekannt** | Kein HomePod-Beleg |

---

## A — Lokal im Apple-Code belegt

| Source | Fundstelle | Erwarteter Inhalt (nur mit Beleg) | Privatdaten-Risiko | Geräteklassen (Beleg) | HomePod |
|--------|------------|-----------------------------------|--------------------|-----------------------|---------|
| `Network` | `MobileDevice.framework`: exakter String `Network`; Key `Sources` | OSS: gzip-CPIO-Archiv mit Geräteordnerstruktur für angeforderte Quelle (libiphone #108) | mittel (Netzwerk-Konfiguration möglich) | MobileDevice = iOS-Geräte-Hosting (Framework-Zweck) | **mittel** — Live: Send OK, sofort EOF, 0 Bytes |
| *(Key)* `Sources` | `MobileDevice.framework`: String `Sources` | Request-Key für Source-Array | — | wie oben | **hoch** (Protokoll-Key) |
| *(Dateiname)* `SystemConfiguration.plist` | `MobileDevice.framework`: String `SystemConfiguration.plist` | *Kein direkter Beleg als Source-Inhalt* — nur Dateiname im Binary | — | wie oben | **unbekannt** (nicht als Source-Name lokal) |

**Nicht lokal als exakter Source-String gefunden:** `AppleSupport`, `VPN`, `WiFi`, `UserDatabases`, `CrashReporter`, `tmp`, `SystemConfiguration`, `InvalidSource`, `StagingEmpty`, `PermissionDenied`, `Acknowledged`.

**MobileDevice file_relay-Fehlertexte (lokal):** `Could not start/send/receive file relay`, `There was an error talking to/receiving bytes from file relay`, Dienst `com.apple.mobile.file_relay`.

**AMPDevicesAgent / CoreDevice / AMPDevices:** Keine file_relay-Source-Namen gefunden.

---

## O — Nur Open Source belegt (libimobiledevice `file_relay.h` / `file_relay.c`)

| Source | Fundstelle | Erwarteter Inhalt (OSS) | Privatdaten | Geräteklassen | HomePod |
|--------|------------|-------------------------|-------------|---------------|---------|
| `AppleSupport` | libimobiledevice `file_relay.h` | gzip-CPIO-Archiv; Ordnerstruktur wie auf Gerät (libiphone #108) | mittel–hoch | iOS (libimobiledevice-Ziel) | unbekannt |
| `Network` | libimobiledevice + lokal `Network` | wie oben | mittel | iOS | mittel (EOF-Live) |
| `VPN` | libimobiledevice | wie oben | mittel | iOS | unbekannt |
| `WiFi` | libimobiledevice | wie oben | mittel (WiFi-Daten) | iOS | unbekannt |
| `UserDatabases` | libimobiledevice; pymobiledevice3 Default in `request_sources` | wie oben | **hoch** (Benutzer-DB) | iOS | unbekannt |
| `CrashReporter` | libimobiledevice; pymobiledevice3 `SRCFILES` | gzip-CPIO; Staging-Verzeichnis `mobile_file_relay.XXXX` in `/tmp` wenn Daten nicht gelesen (libimobiledevice) | mittel–hoch (Crash-Logs) | iOS | unbekannt |
| `tmp` | libimobiledevice | wie oben | **hoch** (unbestimmt) | iOS | unbekannt |
| `SystemConfiguration` | libimobiledevice; pymobiledevice3 `SRCFILES` | wie oben; System-Konfigurationsdateien (semantisch aus Name, OSS) | mittel | iOS | **mittel** — Live: Send OK, errno 54, 0 Bytes |

**Hinweis:** `idevicecrashreport` nutzt `com.apple.crashreportmover` + `com.apple.crashreportcopymobile` (AFC), **nicht** file_relay `CrashReporter` (libimobiledevice `idevicecrashreport.c`).

---

## O — Zusätzlich nur pymobiledevice3 `SRCFILES` (nicht in libimobiledevice-Header)

| Source | Fundstelle | Erwarteter Inhalt (OSS) | Privatdaten | Geräteklassen | HomePod |
|--------|------------|-------------------------|-------------|---------------|---------|
| `Baseband` | pymobiledevice3 `services/file_relay.py` | gzip-CPIO (API-Beschreibung) | mittel | iOS (pymobiledevice3) | unbekannt |
| `MobileAsset` | pymobiledevice3 | wie oben | niedrig–mittel | iOS | unbekannt |
| `VARFS` | pymobiledevice3 | wie oben | unbekannt | iOS | unbekannt |
| `HFSMeta` | pymobiledevice3 | wie oben | niedrig | iOS | unbekannt |
| `Lockdown` | pymobiledevice3 | wie oben | mittel (Lockdown-Daten) | iOS | unbekannt |
| `MobileBackup` | pymobiledevice3 | wie oben | **hoch** | iOS | unbekannt |
| `MobileDelete` | pymobiledevice3 | wie oben | mittel | iOS | unbekannt |
| `MobileInstallation` | pymobiledevice3 | wie oben | mittel | iOS | unbekannt |
| `MobileNotes` | pymobiledevice3 | wie oben | **hoch** | iOS | unbekannt |
| `WirelessAutomation` | pymobiledevice3 | wie oben | mittel | iOS | unbekannt |
| `NANDDebugInfo` | pymobiledevice3 | wie oben | niedrig–mittel | iOS | unbekannt |
| `Ubiquity` | pymobiledevice3 | wie oben | **hoch** (Cloud/iCloud-Bezug im Namen) | iOS | unbekannt |

---

## V — Nur vermutet

| Vermutung | Grund |
|-----------|-------|
| Vollständige Source-Liste auf HomePod/audioOS identisch zu iOS | Kein Apple- oder HomePod-Beleg; `Network` und `SystemConfiguration` verhalten sich auf HomePod abweichend (kein Plist, 0 Bytes) |
| `SystemConfiguration.plist` = Inhalt der Source `SystemConfiguration` | Nur Dateiname lokal; keine Zuordnung zum Relay-Staging belegt |
| `CrashReporter`-Source = gleicher Pfad wie `idevicecrashreport` | Verschiedene Lockdown-Dienste in OSS belegt |

---

## HomePod-Live-Referenz

| Source | Send-RC | Response-Plist | Rohbytes | Socket-Verhalten |
|--------|---------|----------------|----------|------------------|
| `Network` | 0 | nein | 0 | EOF sofort |
| `SystemConfiguration` | 0 | nein | 0 | `ECONNRESET` (errno 54) |
