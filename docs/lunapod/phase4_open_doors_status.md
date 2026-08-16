# Phase 4 — Open Doors Status (HomePod mini <REDACTED_NAME>)

**Stand:** 2026-07-10T19:31Z

---

## Ziel

Vollständiges Verständnis aller **ohne DDI** erreichbaren USB/Lockdown-Kanäle — Grundlage für Luna-Hardware-Nutzung.

---

## Tür-Status

| Tür | Status | Deliverable | Letzter Lauf |
|-----|--------|-------------|--------------|
| USBMux / Pairing | ✅ Transport stabil | `docs/service_catalog.md` | laufend |
| Lockdown | ✅ 57/57 Domains OK | `docs/lockdown_domain_map.md` | `open_doors_baseline_20260710_192959` |
| mobile_image_mounter | ✅ Query-API kartiert | `docs/mobile_image_mounter_api_map.md` | oben |
| installation_proxy | ✅ Browse + Validierungskette | `docs/installation_proxy_api_map.md`, `docs/installation_proxy_validation_chain.md` | Inspection Phase 3 |
| notification_proxy | ⚠️ Teilweise | `docs/notification_event_map.md` | baseline 0 Events; rename/reboot manuell |

---

## installation_proxy — Ergebnis

- **Read-only:** Browse 7 System-Apps, Lookup, 51 Metadaten-Keys, DiagnosticsService-Pfad bekannt
- **Install-Probe (nicht-persistent):** Pipeline bis **Preflight** vollständig kartiert
- **AFC-Fix:** Upload-Integrität verifiziert (`docs/afc_staging_integrity.md`)
- **Hard stop:** Signatur/Mach-O/Policy — ohne echtes Binary kein persistierter Install

Details: `docs/installation_proxy_validation_chain.md`

---

## notification_proxy — offen (User-Aktion)

| Szenario | Status |
|----------|--------|
| `baseline` | ✅ 0 Events (Referenz) |
| `device_rename` | ✅ ≥1 Event |
| `reboot` | ✅ 5 Events |
| `usb_reconnect` | ✅ Transport ✔, 0 Relay-Events |
| `wlan_change` | ⏳ `./tools/run_wlan_change_scenario.sh` (120 s) |
| `home_app` | ✅ 0 Events (<DEVICE_NAME>); Lockdown stabil |
| `developer_mode` | ⏳ falls sichtbar |

```bash
./tools/run_notification_scenario.sh usb_reconnect
./tools/run_usb_reconnect_scenario.sh
```

---

## Nächste sinnvolle Schritte (Luna)

1. **Notification-Szenarien** mit User-Aktion abschließen
2. **Lockdown-Diffs** nach WLAN/Home-App-Änderung (`run_lockdown_domain_sweep.sh wlan_change`)
3. **DiagnosticsService** — nur Beobachtung/Lookup; kein Launch ohne DDI
4. **Kein weiterer Install-Probe-Aufwand** ohne signiertes Binary — Kette ist belegt

---

## Logs (heute)

- `logs/phase4/open_doors_baseline_20260710_192959/`
- `logs/phase4/instproxy_inspection_20260710_192958/`
- `logs/phase4/instproxy_extraction_variants_20260710_192427/`
- `logs/phase2/instproxy_extended_20260710_193059/`
