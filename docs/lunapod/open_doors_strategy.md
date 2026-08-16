# Offene Türen — Projektstrategie (Phase 4)

**Datum:** 2026-07-10 (aktualisiert)  
**Grundsatz:** Maximiere Erkenntnisgewinn aus bereits erreichbaren Diensten. Keine neue Tür suchen.

---

## Leitfrage

**Nicht:** „Wie kommen wir tiefer hinein?“  
**Sondern:** „Welche Fähigkeiten besitzen die bereits erreichbaren Dienste?“

Der HomePod mini wird wie eine **unbekannte API** behandelt.

---

## Abgeschlossen: DDI / CoreDevice

Öffentlicher Entwicklerpfad endet an fehlender öffentlicher `audioOS_DDI`-Variante (belegt).

**Explizit nicht mehr tun:** DDI-Hunts, Xcode/CandidateDDI, CoreDevice-Pfade mit DDI-Bedarf.

---

## Fünf offene Türen

| # | Dienst | Status | Ziel |
|---|--------|--------|------|
| 0 | **USBMux** | RC 0 | Transport — Geräteerkennung, Pairing-Kanal |
| 1 | **Lockdown** | RC 0 | Vollständiger Domain-Sweep, Keys, Typen, Diff über Läufe |
| 2 | **mobile_image_mounter** | RC 0 | Alle Query-Kommandos + Kandidaten-Sweep (ohne Mount/Roll*) |
| 3 | **installation_proxy** | RC 0 | Browse/Lookup/Attribute vollständig, DiagnosticsService vertieft |
| 4 | **notification_proxy** | RC 0 | Gezielte Ereignisse mit Timestamps, Reihenfolge, fired/not-fired |

---

## Regeln (alle Türen)

- Nur **read-only**
- Kein SetValue, kein MountImage, keine Installation, kein Roll*
- Kein DDI, kein CoreDevice
- Keine Firmware-/Geräteänderung
- Kein Root/Exploit-Jagd

---

## Door 1 — Lockdown

**Tools:** `lockdown_domain_sweep.c`, `run_lockdown_domain_sweep.sh`

**Deliverables:** `docs/lockdown_domain_map.md`, `lockdown_interesting_domains.md`, `lockdown_domain_diff.md`

**Pro Domain:** Status, Keys, Datentypen, Größe, Requery-Stabilität, JSON-Archiv.  
**Szenario-Diffs:** separate Runs nach Reboot, WLAN-Änderung, Home-App-Konfiguration.

**Baseline (<REDACTED_NAME>):** 57/59 Domains OK; `(global)` 45 Keys; `disk_usage` mit NANDInfo (35 KB).

---

## Door 2 — mobile_image_mounter

**Tool:** `image_mounter_query_probe.c` (12 bekannte + Kandidaten-Sweep)

**Deliverable:** `docs/mobile_image_mounter_api_map.md`

**Baseline:** DeveloperModeStatus=true; LookupImage Complete; Personalization-Queries OK.

---

## Door 3 — installation_proxy

**Tools:** `installation_proxy_exhaustive_probe.c`, `installation_proxy_inspection_probe.c`, `installation_proxy_extended_probe.c`

**Deliverables:** `docs/installation_proxy_api_map.md`, `docs/installation_proxy_validation_chain.md`

**Baseline:** 7 System-Apps; 51 Metadaten-Keys; LookupArchives/CheckCapabilities = UnknownCommand.

**Install-Validierung (2026-07-10, Phase 3):** Vollständige Kette bis Preflight kartiert. `ErrorDescription` liefert IXErrorDomain-Details; `MissingBundleExecutable` explizit; kein persistierter Install ohne Signatur/Mach-O. Siehe `docs/installation_proxy_validation_chain.md`.

---

## Door 4 — notification_proxy

**Tools:** `notification_multi_observe.c`, `notification_catalog.txt`, `run_notification_scenario.sh`

**Deliverable:** `docs/notification_event_map.md`

**Baseline-Referenz:** 0 Events bei idle — zeigt, dass ohne Zustandsänderung nichts feuert.  
**Pro Szenario:** Timestamps, elapsed_ms, Reihenfolge, SUMMARY_observed / SUMMARY_not_observed.

**Szenarien:** `usb_reconnect`, `device_rename`, `reboot`, `wlan_change`, `home_app`, `developer_mode`, `pairing`

### usb_reconnect (speziell)

USB-Trennung bricht notification_proxy-Socket — erfordert Reconnect-Orchestrierung.

```bash
./tools/run_usb_reconnect_scenario.sh
# Vor Monitor: before-Snapshots (Lockdown + image_mounter + instproxy)
# Während Monitor: USB-Kabel trennen + wieder verbinden
# Danach: after-Snapshots + Vergleichsmatrix
```

Tool: `usb_reconnect_monitor.c` — protokolliert `TRANSPORT_EVENT` auch ohne RelayNotification.  
Report: `docs/usb_reconnect_report.md`

---

## Orchestrierung

```bash
# Alle vier Türen (Lockdown + image_mounter + instproxy + notification)
./tools/run_open_doors_campaign.sh baseline

# Einzelnes Notification-Szenario (User-Aktion während Lauf)
./tools/run_notification_scenario.sh usb_reconnect [udid]

# Lockdown nach Reboot/WLAN
./tools/run_lockdown_domain_sweep.sh reboot
```

Logs: `logs/phase4/open_doors_*` bzw. `logs/phase4/notification_<scenario>_*`

---

## Luna-Ziel (unverändert)

Hardware des HomePod mini (Mikrofone, Lautsprecher, angrenzende Systemfunktionen) für Luna nutzbar machen — zuerst durch **vollständiges Verständnis** aller erreichbaren Kanäle.

Jedes Attribut, jeder Parameter und jede Beobachtung kann später entscheidend sein.
