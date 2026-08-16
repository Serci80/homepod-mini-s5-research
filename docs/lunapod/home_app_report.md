# home_app — Szenario-Report

**Generiert:** 2026-07-10T19:54:57Z
**Log:** `/Users/<USER>/Desktop/LunaPod_Export/logs/phase4/home_app_20260710_195149`

## Aktion (User-bestätigt)

Raum auf **<DEVICE_NAME>** geändert während 90 s Monitor-Fenster.

## Ergebnis

| Prüfpunkt | Ergebnis |
|-----------|----------|
| Notification Events | **0
0** — (keine) |
| Lockdown Keys Δ (Typ/Größe) | ## Geänderte Keys (Typ/Größe) |
| `com.apple.mobile.home` | 0 Keys, unverändert |
| `com.apple.mobile.homekit` | 0 Keys, unverändert |
| PersonalizationNonce | stabil |
| installation_proxy | stabil (7 Apps) |

## Lockdown `(global)` Werte

| Key | before | after |
|-----|--------|-------|
| `DeviceName` | <REDACTED_NAME> | <REDACTED_NAME> |
| `BootSessionID` | <UUID> | <UUID> |
| `HostAttached` | true | true |

## Interpretation

Home-App-Raumänderung (<DEVICE_NAME>) erreicht **keinen** der 15 USB-`notification_proxy`-Observe-Namen und ändert **keine** Lockdown-Domain sichtbar (inkl. `mobile.home` / `mobile.homekit` — beide leer).
Home-Konfiguration läuft über HomeKit/iCloud, nicht über den klassischen Lockdown-Notification-Kanal.

## Events (Log-Auszug)

```
listen_timeout_sec	90
recv_messages	0
SUMMARY_observed_count	0
SUMMARY_not_observed	com.apple.mobile.lockdown.host_attached
SUMMARY_not_observed	com.apple.mobile.lockdown.host_detached
SUMMARY_not_observed	com.apple.mobile.lockdown.device_name_changed
SUMMARY_not_observed	com.apple.mobile.lockdown.developer_mode_status
SUMMARY_not_observed	com.apple.mobile.lockdown.pair
SUMMARY_not_observed	com.apple.mobile.application_installed
SUMMARY_not_observed	com.apple.mobile.application_uninstalled
SUMMARY_not_observed	com.apple.mobile.lockdown.sync_cancelled
SUMMARY_not_observed	com.apple.mobile.lockdown.sync_finished_requesting_full_sync
SUMMARY_not_observed	com.apple.mobile.lockdown.sync_lock_request
SUMMARY_not_observed	com.apple.mobile.lockdown.wireless_sync_failed
SUMMARY_not_observed	com.apple.mobile.lockdown.backup_did_finish
SUMMARY_not_observed	com.apple.mobile.lockdown.activation_state
SUMMARY_not_observed	com.apple.mobile.data_sync.sync_did_start
SUMMARY_not_observed	com.apple.mobile.data_sync.sync_did_finish
```
