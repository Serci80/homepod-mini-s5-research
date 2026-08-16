# Mux-Dienste — Was du damit machen kannst

**Datum:** 2026-07-10  
**Gerät:** HomePod mini `AudioAccessory5,1` · gepairt · USB `0x12B0`  
**Stand:** nach Extended-Probe `image_mounter_extended_probe_latest` + `devicectl ddiServices` (2026-07-10)

---

## Kurzüberblick

| Dienst | SecureStart | Praktischer Nutzen auf HomePod | Root/DFU |
|--------|-------------|-------------------------------|----------|
| **Lockdown (Session)** | Session RC 0 | Geräteinfos lesen (`GetValue`) | Nein |
| **insecure_notification_proxy** | RC 0 | System-Events **beobachten** | Nein |
| **notification_proxy** | RC 0 | Wie oben (SSL-Variante, iOS) | Nein |
| **mobile_image_mounter** | RC 0 | Developer-Mode + Image-Lookup **funktionieren** (read-only) | Nein |
| **heartbeat** | RC 0 | Verbindung am Leben halten / Watchdog | Nein |
| **installation_proxy** | RC 0 | **7 System-Apps** lesen (Browse/Lookup) | Nein |
| **house_arrest** | RC 0 | Vend schlägt fehl trotz Container-Pfaden | Nein |
| **file_relay** | RC 0 | Diagnose-Archive — **auf HomePod defekt** | Nein |

---

## 1. Lockdown (kein separater Service-Start nötig)

**Was geht:**
- `AMDeviceConnect` + `StartSession` + `GetValue`
- ProductType, OS-Version, ChipID, BoardId, Gerätename, …

**Was nicht geht (bisher):**
- `SetValue`, Pair/Unpair, Reboot, EnterRecovery

**Tool:** `tools/lockdown_getvalue_live.c`

```bash
clang -o tools/lockdown_getvalue_live tools/lockdown_getvalue_live.c \
  /System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice \
  -framework CoreFoundation
./tools/lockdown_getvalue_live    # UDID optional
```

---

## 2. notification_proxy / insecure_notification_proxy

**Protokoll:** 4-Byte-Big-Endian-Länge + XML-Plist  
**Client → Gerät:** `ObserveNotification` mit `Name`  
**Gerät → Client:** `RelayNotification` wenn Event eintritt

**Was du damit machen kannst:**
- Auf **Systemereignisse lauschen** (z. B. `com.apple.mobile.lockdown.host_attached`)
- Zustandsänderungen beobachten ohne Dateizugriff
- Bug-Hunt: unerwartete Events, Crashes, Timing

**Was nicht geht:**
- Kein Code ausführen
- `PostNotification` nur mit Vorsicht (kann Gerätezustand beeinflussen — bisher nicht genutzt)

**Bereits getestet (`phase3_20260710_165633`):**
- 7 Notification-Namen parallel, 60 s Lauschen: alle `ObserveNotification` Send RC **0**, **0** `RelayNotification`-Events (ruhiges Fenster)

**Tool:** `./tools/notification_observe_extended_probe` oder `./tools/run_phase3_probes.sh`

---

## 3. mobile_image_mounter

**Protokoll:** 4-Byte-BE-Länge + XML-Plist

### Implementierung auf HomePod mini (belegt 2026-07-10)

| Command | HomePod | Ergebnis |
|---------|---------|----------|
| `QueryDeveloperModeStatus` | **Ja** | `DeveloperModeStatus=true` |
| `LookupImage` (`Developer`) | **Ja** | `Status=Complete`, `ImageSignature` |
| `LookupImage` (`Personalized`) | **Ja** | `Status=Complete`, `ImageSignature` |
| `LookupImage` (`DeveloperDiskImage`) | **Ja** | `Status=Complete`, `ImageSignature` |
| `QueryNonce` (`DeveloperDiskImage`) | **Ja** | `PersonalizationNonce` 48 Bytes |
| `QueryPersonalizationIdentifiers` | **Ja** | 8 Keys (ChipID, BoardId, UniqueChipID, SecurityDomain, …) |
| `QueryPersonalizationManifest` | **Teilweise** | `InternalError` ohne `ImageSignature` im Request |
| `QueryCryptexNonce` | **Nein** | EOF nach Send (Verbindung zu) |
| `MountImage` / `ReceiveBytes` | **Ungetestet** | bewusst nicht ausgeführt |

Log: `logs/phase2/image_mounter_extended_probe_latest.stdout.txt`

**`devicectl device info ddiServices`:** Host versucht `tvOS_DDI` — Fehler `0xE800010F` (keine Variante für `boardID:34`, `chipID:32774`). Trotzdem ist auf dem Gerät bereits ein Developer-Image `Complete` (vermutlich eingebettet/automatisch gemountet, nicht aus Host-DDI-Bundle).

**Read-only Commands (OSS):**
- `QueryDeveloperModeStatus`
- `LookupImage` + `ImageType`
- `QueryNonce` / `QueryPersonalizationIdentifiers` (ohne Upload)

**Was du damit machen kannst (iOS-Geräte typisch):**
- Prüfen ob Developer-Disk gemountet ist
- Developer-Mode-Status lesen
- **Vor** einem Mount: Personalization-Infos abfragen

**Bereits getestet (`20260710_160844`):**
- `QueryDeveloperModeStatus` → `DeveloperModeStatus` = **true**
- `LookupImage` (ImageType=Developer) → `Status` = **Complete**, Schlüssel `ImageSignature` vorhanden
- Protokoll: 4-Byte-BE-Länge + XML-Plist (wie notification_proxy)

**Was das praktisch heißt:**
- Der HomePod meldet Developer-Mode als **aktiv**
- Ein Developer-Image scheint **bereits gemountet** oder zumindest als „Complete“ registriert
- **Kein** Mount/Upload/Restore in unseren Probes — nur Abfragen

**Tool:**

```bash
./tools/image_mounter_query_probe
```

Ergebnis: `logs/phase2/mux_probes_20260710_160844/image_mounter_query.stdout.txt`

---

## 4. heartbeat

**Typisch:** Keepalive zwischen Host und Gerät während langer Sessions.

**Auf HomePod:** SecureStart RC 0, idle recv EOF — **kein** Protokolltest mit Send bisher.

**Nutzen:** Session stabil halten während andere Dienste laufen.

---

## 5. installation_proxy

**Protokoll:** 4-Byte-BE-Länge + XML-Plist (wie notification_proxy)

**Read-only Commands (belegt 2026-07-10):**

| Command | HomePod | Ergebnis |
|---------|---------|----------|
| `Browse` (`ApplicationType=Any/System`) | **Ja** | 7 Apps, Status Complete |
| `Browse` (`ApplicationType=Internal/User`) | **Ja** | 0 Apps |
| `Browse` + `ReturnAttributes` | **Ja** | Path, Container, ApplicationType, … |
| `Lookup` + `BundleIDs` | **Ja** | 5/5 angefragte Bundles gefunden |
| `LookupArchives` | **Nein** | `UnknownCommand` |

**Alle 7 System-Apps:** `DiagnosticsService`, `Music` (AirMusic), `NowPlayingCap`, `HPSetup`, `podcasts` (AirPodcasts), `Home` (HomePlaceholder), `ChannelDemoCap` — jeweils unter `/Applications/*.app` mit Container unter `/private/var/mobile/Containers/Data/Application/<UUID>`.

**Tool:** `./tools/run_installation_proxy_extended.sh` — Log: `logs/phase2/instproxy_extended_20260710_164600/`

---

## 6. house_arrest

**Typisch (iOS):** Zugriff auf Dateien einer installierten App (`VendContainer` / `VendDocuments`).

**Auf HomePod:** SecureStart RC 0, Protokoll OK — aber **`InstallationLookupFailed`** für alle aus `installation_proxy` bekannten Bundles.

**Widerspruch:** `installation_proxy` liefert Path + Container-UUID; `house_arrest` findet dieselben Bundle-IDs nicht. Vermutlich separate Vend-Registry (nur iOS-User-Apps / File-Sharing), nicht die Browse-Liste.

**Praktischer Nutzen auf HomePod:** **kein** AFC-Jackpot über diesen Pfad.

```bash
./tools/run_house_arrest_probes.sh
```

---

## 7. file_relay — abgeschlossen

**Zweck:** Crash-/Diagnose-Archive (CPIO/gzip).

**HomePod:** Send OK, Antwort **immer** leer/Reset — **nicht nutzbar**.

---

## 8. RSD-Dienste (`.remote`, logTransfer, …)

**Erreichbar über:** `remotectl`, CoreDevice, NCM — **nicht** über `AMDeviceSecureStartService` mit RSD-Namen.

| Dienst | Idee | Stand |
|--------|------|-------|
| `logTransfer` / `logRelay` | Logs/OSAnalytics | SecureStart FAIL; Port oft ECONNREFUSED |
| `tunnelservice` | CoreDevice-Tunnel | SecureStart FAIL |
| `lockdown.remote.untrusted` | Lockdown über RSD | SecureStart FAIL — GetValue geht direkt |

**Alternative:** `remotectl echo`, `devicectl` (signiert), Tunnel-Service — separat testen.

---

## 9. Was du **jetzt konkret** tun kannst

```bash
cd /Users/<USER>/Desktop/LunaPod_Export
chmod +x tools/run_mux_minimal_probes.sh
./tools/run_mux_minimal_probes.sh
```

1. **Geräteinfos** — `lockdown_getvalue_live` (funktioniert)
2. **Events beobachten** — `notification_observe_probe` (Protokoll OK, Events bei Bedarf länger lauschen)
3. **Image-Mounter Status** — `image_mounter_query_probe` (read-only)
4. **App-Inventar** — `run_installation_proxy_extended.sh` (Browse/Lookup)
5. **Katalog** — `docs/service_catalog.md`, Anomalien — `docs/bug_findings.md`

**Nicht möglich mit aktuellem Stand:**
- Root / Shell
- DFU / irecovery
- Crash-Logs via file_relay
- Firmware mounten (ohne bewussten Mount-Pfad — nicht empfohlen ohne klares Ziel)

---

## 10. Bug-Hunt-Fokus (sinnvoll)

| Priorität | Aktion |
|-----------|--------|
| 1 | ~~`image_mounter_query_probe` extended~~ — **erledigt** (siehe Matrix in `mux_services_praxis.md`) |
| 2 | ~~Notification 60 s lauschen~~ — **erledigt** (7 Observes OK, 0 Events im Fenster) |
| 4 | ~~CoreDevice DiagnosticsService~~ — **erledigt negativ** (DDI 0xE800010F blockiert alles) |
| 5 | ~~`assertion_agent` extended~~ — **erledigt negativ** (EOF + API null) |
| 3 | ~~`QueryNonce` read-only~~ — **erledigt** (48-Byte-Nonce) |
| 6 | ~~`installation_proxy` extended Browse/Lookup~~ — **erledigt** (7 System-Apps, LookupArchives UnknownCommand) |

Kein erneuter USB-Reset-Sweep.
