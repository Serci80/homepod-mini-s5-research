# DDI Service Map — HomePod mini (<DEVICE_NAME>)

> **Archiv / abgeschlossen (2026-07-10):** Öffentlicher DDI-Pfad ausgeschöpft. Aktive Priorität → **`docs/phase4_luna_hardware_research.md`**. Dieses Dokument bleibt Referenz für Mux-vs-CoreDevice-Zweite-Ebene.

**Datum:** 2026-07-10  
**Lauf:** `ddi_service_map_20260710_162727`  
**Tools:** `tools/run_ddi_service_map.sh`, `tools/ddi_service_discovery.c`

---

## Kernerkenntnis: Zwei Ebenen

| Ebene | Status | Quelle |
|-------|--------|--------|
| **Image-Mounter** (Cryptex/DDI-Image registriert) | `LookupImage` → **Complete** (Developer/Personalized/DeveloperDiskImage) | `image_mounter_state.txt` |
| **DDI Services** (LaunchDaemons aus DDI-Bundle aktiv) | **`ddiServicesAvailable: false`** | `devicectl_info_details.txt` |

> Das „gemountete Image“ bei `mobile_image_mounter` ist **nicht** dasselbe wie **aktive DDI-Dienste**.  
> Der Jackpot (Debug, Sysdiagnose, App-Spawn, Dateitransfer) steckt in der **zweiten Ebene** — die ist aktuell **aus**.

`devicectl device info ddiServices --no-auto-mount-ddis`:
```text
Developer Disk image Services are not enabled on <DEVICE_NAME>.
```

Gleichzeitig: `developerModeStatus: enabled` (CoreDevice) und `DeveloperModeStatus: true` (image_mounter).

---

## Jetzt erreichbar (ohne DDI-Daemons)

### USB-Mux (`AMDeviceSecureStartService` RC 0)

| Dienst | Nutzen (potenziell) | Protokoll-Stand |
|--------|---------------------|-----------------|
| `com.apple.mobile.mobile_image_mounter` | DDI-Status/Nonce/Personalization | Queries OK |
| `com.apple.mobile.insecure_notification_proxy` | System-Events | Observe OK |
| `com.apple.mobile.notification_proxy` | wie oben (SSL) | Socket OK |
| `com.apple.mobile.heartbeat` | Keepalive | idle EOF |
| `com.apple.mobile.house_arrest` | App-Container (iOS; HomePod unwahrscheinlich) | idle EOF |
| `com.apple.mobile.file_relay` | Diagnose-Archive | **defekt** auf HomePod |
| `com.apple.mobile.installation_proxy` | **neu:** App-Installations-Proxy | Socket OK, ungetestet |
| `com.apple.mobile.assertion_agent` | **neu:** Assertions | Socket OK, ungetestet |

### RSD sichtbar (`remotectl dumpstate` ncm-1), aber SecureStart FAIL (`0xe8000003`)

| Dienst | Port (lokal) | Hinweis |
|--------|--------------|---------|
| `com.apple.osanalytics.logTransfer` | 59986 | über Tunnel/remotectl, nicht SecureStart |
| `com.apple.osanalytics.logRelay` | 59987 | wie oben |
| `com.apple.mobile.lockdown.remote.untrusted` | — | Lockdown über RSD |
| `com.apple.internal.dt.coredevice.untrusted.tunnelservice` | — | CoreDevice-Tunnel |
| `com.apple.mobile.insecure_notification_proxy.remote` | — | RSD-Variante |

---

## DDI-Jackpot: erwartet nach `enableddiservices`, aktuell **abwesend**

Aus `tvOS_DDI` LaunchDaemons (Host-Bundle inspiziert). Alle **13** Namen: SecureStart **FAIL** `0xe8000003`, **nicht** in `remotectl dumpstate` Services-Liste.

| RSD-Service | Daemon | Würde ermöglichen |
|-------------|--------|-------------------|
| `com.apple.coredevice.debugserverproxy` | dtdebugproxyd | **LLDB/Debug** (debugserver-Proxy) |
| `com.apple.internal.dt.remote.debugproxy` | dtdebugproxyd | interne Debug-Variante |
| `com.apple.coredevice.appservice` | dtappserviced | Apps listen/spawn/install, Prozesse, Reboot |
| `com.apple.coredevice.openstdiosocket` | dtappserviced | stdio für gespawnte Prozesse |
| `com.apple.coredevice.deviceinfo` | dtdeviceinfod | Extended device info, MobileGestalt |
| `com.apple.coredevice.diagnosticsservice` | dtdiagnosticsd | **sysdiagnose** capture |
| `com.apple.coredevice.fileservice.control` | dtfileserviced | Dateiliste/Transfer (control) |
| `com.apple.coredevice.fileservice.data` | dtfileserviced | Datei-Datenkanal |
| `com.apple.dt.testmanagerd.remote` | testmanagerd | XCTest-Steuerung |
| `com.apple.dt.testmanagerd.remote.automation` | testmanagerd | UI-Automation |
| `com.apple.gputools.remote.agent` | gputoolstransportd | GPU-Profiling |
| `com.apple.instruments.dtservicehub` | (Instruments) | Instruments-Backend |
| `com.apple.dt.remoteFetchSymbols` | dtfetchsymbolsd | Symbol-Fetch |

CoreDevice listet die Fähigkeit **`Enable Developer Disk Image Services`** (`com.apple.coredevice.feature.enableddiservices`) — aber Auto-Mount vom Host scheitert:

```text
0xE800010F — missing variant for boardID:34 | chipID:32774 | securityDomain:1
DDIPath: tvOS_DDI
```

---

## Blocker für den Jackpot

1. **Host-DDI passt nicht** — kein audioOS-DDI-Bundle mit Variante für `AudioAccessory5,1` / t8006.
2. **DDI-Daemons laufen nicht** — trotz `LookupImage=Complete` keine DDI-Services in RSD.
3. **RSD-Dienste** brauchen **Tunnel** (`tunnelservice` + CoreDevice), nicht klassisches `SecureStart` mit vollem RSD-Namen.

---

## Nächste Schritte (priorisiert)

| Prio | Aktion | Ziel |
|------|--------|------|
| 1 | `remotectl` + Tunnel auf `logTransfer`/`tunnelservice` | Baseline-RSD ohne DDI testen |
| 2 | CoreDevice `enableddiservices` (wenn passendes DDI existiert) | DDI-Daemons starten, dumpstate erneut |
| 3 | Nach Enable: erneut `run_ddi_service_map.sh` | Vorher/Nachher-Vergleich |
| 4 | ~~`installation_proxy` Browse~~ — **erledigt** (7 Apps inkl. `DiagnosticsService`) |
| 5 | ~~RSD heartbeat/netcat~~ — heartbeat OK, netcat FAIL, TCP ports ECONNREFUSED |

```bash
./tools/run_ddi_service_map.sh
./tools/run_rsd_mux_probes.sh
```

---

## RSD + installation_proxy (Lauf `rsd_mux_probes_20260710_163135`)

### RSD (`remotectl` auf `ncm-1`)

| Test | Ergebnis |
|------|----------|
| `heartbeat` (6 Dienste) | **6/6 OK** — Gerät/Tunnel lebt |
| `netcat` (connect-only) | **0/6** — `Unable to connect` (Exit 69) |
| TCP `127.0.0.1:59986/59987` | **ECONNREFUSED** (Ports in JSON, kein Lauscher) |
| `relay` logTransfer | FAIL (Exit 69) |

**Folgerung:** RSD-Transport bis Gerät OK; **kein** Dienst-Socket ohne aktiven Listener/Tunnel-Bridge. `tunnelservice` allein reicht nicht — DDI-Services oder CoreDevice-Assertion nötig.

### `installation_proxy` Browse (Mux)

| Feld | Wert |
|------|------|
| SecureStart | RC 0 |
| Browse | **7 Apps**, Status Complete |
| Bundle-IDs (Auszug) | `com.apple.DiagnosticsService`, `com.apple.Music`, `com.apple.NowPlayingCap`, `com.apple.HPSetup`, `com.apple.podcasts`, … |

**Jackpot-Hinweis:** `com.apple.DiagnosticsService` ist auf dem HomePod installiert — potenzieller Pfad zu Diagnose über App/Container (nicht file_relay).

Log: `logs/phase2/rsd_mux_probes_20260710_163135/`

---

## house_arrest + assertion_agent (Lauf `house_arrest_probes_20260710_163947`)

### `house_arrest` VendContainer / VendDocuments

| Bundle-ID | Command | Ergebnis |
|-----------|---------|----------|
| `com.apple.DiagnosticsService` | VendContainer / VendDocuments | `InstallationLookupFailed` |
| `com.apple.HPSetup` | VendContainer / VendDocuments | `InstallationLookupFailed` |
| `com.apple.Music` | VendContainer | `InstallationLookupFailed` |
| `com.apple.NowPlayingCap` | VendDocuments | `InstallationLookupFailed` |

**Bedeutung:** Protokoll funktioniert (Send/Recv RC 0), aber **kein Container-Zugriff** — trotz `installation_proxy` Container-Pfaden (siehe unten). Kein AFC-Jackpot über diesen Pfad.

---

## installation_proxy extended (Lauf `instproxy_extended_20260710_164600`)

### Browse / Lookup (Mux, read-only)

| Test | Ergebnis |
|------|----------|
| `Browse` Any / System | **7 Apps**, Complete |
| `Browse` Internal / User | **0 Apps** |
| `Lookup` (5 Bundles) | **5/5** Complete |
| `LookupArchives` | `UnknownCommand` |

### Vollständige App-Liste

| Bundle-ID | Path | Container (Data) |
|-----------|------|------------------|
| `com.apple.DiagnosticsService` | `/Applications/DiagnosticsService.app` | `…/<UUID_REDACTED>` |
| `com.apple.Music` | `/Applications/AirMusic.app` | `…/<UUID_REDACTED>` |
| `com.apple.NowPlayingCap` | `/Applications/NowPlayingCap.app` | `…/<UUID_REDACTED>` |
| `com.apple.HPSetup` | `/Applications/HPSetup.app` | `…/<UUID_REDACTED>` |
| `com.apple.podcasts` | `/Applications/AirPodcasts.app` | `…/<UUID_REDACTED>` |
| `com.apple.Home` | `/Applications/HomePlaceholder.app` | `…/<UUID_REDACTED>` |
| `com.apple.ChannelDemoCap` | `/Applications/ChannelDemoCap.app` | `…/<UUID_REDACTED>` |

Alle `ApplicationType=System`. Keine User-/Internal-Apps.

### house_arrest-Widerspruch (geklärt)

`installation_proxy` kennt Path + Container; `house_arrest` → `InstallationLookupFailed` für dieselben Bundle-IDs. **Folgerung:** Browse/Lookup ≠ Vend-Registry — System-Bundles auf audioOS sind für Container-Vending nicht freigegeben (kein `UIFileSharingEnabled` in Antwort).

```bash
./tools/run_installation_proxy_extended.sh
```

Log: `logs/phase2/instproxy_extended_20260710_164600/`

### `assertion_agent` (erweitert `phase3_20260710_165633`)

| Test | Ergebnis |
|------|----------|
| SecureStart | RC 0 |
| `Command` / `CommandKey` + vollständige Keys | Send RC 0, Recv **EOF** (recv_rc=2) |
| `AMDevicePowerAssertionCreate` (offizielle API) | **`null`** — keine Assertion erstellt |
| `CommandListAssertions` / `CommandRemoveAssertion` | Send OK, Recv EOF |

**Folgerung:** `assertion_agent` auf HomePod ist ein **Stub** — Verbindung OK, aber keine Plist-Antwort und keine API-Assertion. Kein Power-/Tunnel-Assertion-Pfad.

```bash
./tools/run_phase3_probes.sh
./tools/power_assertion_api_probe
```

---

## Phase 3 — DiagnosticsService + Notifications (Lauf `phase3_20260710_165633`)

### CoreDevice / `devicectl` (DiagnosticsService)

| Befehl | Ergebnis |
|--------|----------|
| `device info apps` (DiagnosticsService) | **FAIL** CoreDeviceError **12040** |
| `device info processes` (Diag-Filter) | **FAIL** 12040 |
| `device info files` (appDataContainer) | **FAIL** 12040 |
| `device info files` (systemCrashLogs) | **FAIL** 12040 |
| `device sysdiagnose --dry-run-only` | **FAIL** 12040 |
| `device notification observe` | **FAIL** 12040 |

Ursache durchgängig: Host-DDI-Mount `tvOS_DDI` → **`0xE800010F`** (keine Variante `DeveloperDiskImage | boardID:34 | chipID:32774`). **DiagnosticsService über CoreDevice ohne audioOS-DDI nicht erreichbar** — trotz `installation_proxy` und `DeveloperModeStatus=true`.

### `notification_proxy` extended (Mux, 60 s)

| Test | Ergebnis |
|------|----------|
| 7× `ObserveNotification` | Send **RC 0** (host_attached, host_detached, device_name_changed, developer_mode_status, pair, application_installed/uninstalled) |
| Events in 60 s | **0** (kein RelayNotification) |

Protokoll funktioniert; Events nur bei tatsächlicher Zustandsänderung (z. B. USB-Reconnect, Rename).

Log: `logs/phase2/phase3_20260710_165633/`

```bash
./tools/run_diagnostics_path_probe.sh
./tools/run_phase3_probes.sh
```
