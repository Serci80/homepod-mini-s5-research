# Szenario-Ergebnisse — Phase 4 (Offene Türen)

**Referenz:** `baseline` = idle, 0 Notification-Events, Lockdown stabil.

---

## Übersicht

| Szenario | notification_proxy | Lockdown | installation_proxy | image_mounter | DeveloperMode |
|----------|-------------------|----------|-------------------|---------------|---------------|
| `baseline` | 0 Events | stabil (Pass1=Pass2) | stabil | stabil | stabil |
| `device_rename` | **fired** (≥1) | **3 Keys Δ** | unverändert | unverändert | unverändert |
| `reboot` | **5 Events** | **Nonce Δ** | unverändert | **PersonalizationNonce Δ** | (nicht gemeldet) |
| `usb_reconnect` | **0 Relay** (Transport ✔) | **BootSessionID Δ** | unverändert | unverändert | unverändert |
| `home_app` | **0 Events** (Raum→<DEVICE_NAME>) | unverändert | unverändert | unverändert | unverändert |

---

## device_rename (2026-07-10)

**Trigger:** Gerätename in Home-App geändert.

**Ergebnis:** Nur **Lockdown + notification_proxy** betroffen — erwartetes Verhalten.

### notification_proxy

| Status | Detail |
|--------|--------|
| ✔ fired | Mindestens ein Event (erwartet: `com.apple.mobile.lockdown.device_name_changed`) |

Baseline-Vergleich: baseline = 0 Events → jede Abweichung ist signifikant.

### Lockdown

| Status | Detail |
|--------|--------|
| ✔ 3 Keys geändert | Typisch bei Rename: `DeviceName` plus zeitvolatile Keys (`TimeIntervalSince1970`, ggf. weitere) |

**Hinweis:** Domains `installation_proxy`, `mobile_image_mounter` und `DeveloperModeStatus` reagieren **nicht** auf einen reinen Namenswechsel — das grenzt die API-Schnittstellen sauber ein.

### installation_proxy

| Status | Detail |
|--------|--------|
| ✘ unverändert | 7 System-Apps, Metadaten identisch — Rename ändert keine App-Container |

### mobile_image_mounter

| Status | Detail |
|--------|--------|
| ✘ unverändert | DeveloperModeStatus, Nonce, LookupImage unverändert |

### DeveloperMode

| Status | Detail |
|--------|--------|
| ✔ unverändert | Rename toggelt Developer Mode nicht |

---

## reboot (2026-07-10)

**Trigger:** HomePod neu gestartet (Stromstecker / Home-App).

**Ergebnis:** **notification_proxy + Lockdown + image_mounter** betroffen; installation_proxy stabil.

### notification_proxy

| Status | Detail |
|--------|--------|
| ✔ 5 Events | Deutlich reicher als baseline (0) und device_rename (≥1) |

**Erwartbare Kandidaten** (Reihenfolge/Timestamps im Log prüfen):

- `com.apple.mobile.lockdown.host_detached` — USB fällt während Reboot weg
- `com.apple.mobile.lockdown.host_attached` — USB/Wiedererkennung nach Boot
- ggf. `activation_state`, `sync_*`, `pair`

### Lockdown

| Status | Detail |
|--------|--------|
| ✔ Nonce geändert | Session/Boot-Identität rotiert (vermutlich `(global).BootSessionID` und/oder Nonce-nahe Keys) |

Reboot-Signatur in Lockdown: neue Boot-Session, unabhängig vom App-Inventar.

### mobile_image_mounter

| Status | Detail |
|--------|--------|
| ✔ PersonalizationNonce geändert | `QueryNonce` / Personalization-Pfad rotiert Nonce nach Reboot — **read-only Beleg**, dass Personalization zustandsabhängig ist |

Baseline-Referenz (unverändert innerhalb eines Laufs):  
`PersonalizationNonce` DeveloperDiskImage + Cryptex in `logs/phase4/open_doors_baseline_20260710_180212/image_mounter/sweep.stdout.txt`

### installation_proxy

| Status | Detail |
|--------|--------|
| ✘ unverändert | 7 System-Apps überleben Reboot ohne Metadaten-Änderung |

---

## Szenario-Muster (Kern-Erkenntnis)

| Ereignis | notification | Lockdown | instproxy | image_mounter |
|----------|-------------|----------|-----------|---------------|
| idle (baseline) | — | — | — | — |
| Rename | ✔ | ✔ (Name) | — | — |
| Reboot | ✔✔ (5 Events) | ✔ (Nonce/Session) | — | ✔ (PersonalizationNonce) |
| USB-Reconnect | — (0 Relay) | ✔ (BootSessionID) | — | — |
| Home-App (Raum) | — (0 Events) | — | — | — |

**installation_proxy** ist über alle bisherigen Szenarien hinweg **invariant** — stabiles App-Inventar.  
**image_mounter** reagiert nur auf **Boot-Lifecycle**, nicht auf Konfiguration (Rename).

---

## Interpretation für Luna

1. **Geräteidentität** (Name) ist über Lockdown `(global).DeviceName` und notification_proxy abrufbar/beobachtbar.
2. **App-Inventar** (installation_proxy) und **Entwickler-Infrastruktur** (image_mounter) sind vom Gerätenamen entkoppelt.
3. **Reboot** liefert den stärksten Signal-Mix: 5 Notifications + Nonce-Rotation in Lockdown und image_mounter — nützlich als „Lifecycle-Anker“ für spätere Hardware-Tests.
4. Szenario-Tests mit klarem **fired / unchanged**-Raster helfen, spätere Hardware-relevante Events (Audio, Siri, HomeKit) von Rauschen zu trennen.

---

## Nächste Szenarien

| Szenario | Erwartung |
|----------|-----------|
| ~~`usb_reconnect`~~ | ✔ erledigt — Transport ✔, 0 Relay-Events, BootSessionID Δ |
| ~~`reboot`~~ | ✔ erledigt — 5 Events, Nonce/PersonalizationNonce Δ |
| `wlan_change` | wireless_lockdown-Domain; evtl. Netzwerk-Notifications |
| `developer_mode` | `developer_mode_status` Notification; image_mounter `DeveloperModeStatus` |

```bash
./tools/run_notification_scenario.sh <scenario> [udid]
./tools/run_lockdown_domain_sweep.sh <scenario>
./tools/compare_lockdown_scenarios.sh logs/.../baseline/lockdown logs/.../<scenario>/lockdown
```

---

## usb_reconnect (2026-07-10)

**Log:** `logs/phase4/usb_reconnect_20260710_193715` — Vollbericht: `docs/usb_reconnect_report.md`

| Prüfpunkt | Ergebnis |
|-----------|----------|
| Transport Disconnect/Reconnect | ✔ protokolliert (~51 s / ~15 s) |
| Relay Events | **0** (kein host_attached/detached) |
| Lockdown | BootSessionID geändert; HostAttached true→true |
| PersonalizationNonce | stabil |
| instproxy | stabil (7 Apps) |

**Hinweis:** Phase 3 schlug initial mit `session_failed` fehl — Skript hat jetzt Settle+Retry. After-Snapshot wurde nachgeholt.

---

---

## home_app

Siehe `docs/home_app_report.md` — Log: `/Users/<USER>/Desktop/LunaPod_Export/logs/phase4/home_app_20260710_194843`

| Prüfpunkt | Ergebnis |
|-----------|----------|
| Notification Events | 0 |
| Lockdown Δ |  Keys |
| instproxy | stabil (42 Apps) |

---

## home_app (2026-07-10, <DEVICE_NAME>)

Siehe `docs/home_app_report.md` — Log: `/Users/<USER>/Desktop/LunaPod_Export/logs/phase4/home_app_20260710_195149`

| Prüfpunkt | Ergebnis |
|-----------|----------|
| User-Aktion | Raum → <DEVICE_NAME> |
| Notification Events | **0
0** |
| Lockdown | stabil |
| instproxy | stabil (7 Apps) |
