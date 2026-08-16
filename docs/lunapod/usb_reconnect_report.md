# usb_reconnect — Szenario-Report

**Generiert:** 2026-07-10T19:46Z  
**Log (Monitor):** `logs/phase4/usb_reconnect_20260710_193715`  
**Log (After-Lockdown, User):** `logs/phase4/lockdown_domain_sweep_20260710_194402`

---

## Ergebnis (<REDACTED_NAME>, 2026-07-10)

| Prüfpunkt | Erwartet | Ergebnis |
|-----------|----------|----------|
| Transport Disconnect | ja | ✔ `notification_socket_lost` @ 19:38:17Z |
| Transport Reconnect | ja | ✔ `usb_reconnected` @ 19:38:32Z (~15 s) |
| Relay Notifications | host_detached/attached? | **0** — keine RelayNotification trotz Observe |
| Lockdown HostAttached | toggelt? | **true → true** (unverändert) |
| Lockdown BootSessionID | stabil? | **geändert** (Wert-Diff, siehe unten) |
| PersonalizationNonce | stabil | ✔ identisch |
| DeveloperModeStatus | stabil | ✔ true |
| installation_proxy | stabil | ✔ 7 Apps |

---

## Transport-Timeline

```
19:37:26  usb_initial_present
19:38:17  notification_socket_lost   ← Kabel getrennt (~51 s nach Start)
19:38:32  usb_reconnected            ← wieder verbunden (~15 s later)
19:38:32+ post_reconnect_listen 45s → 0 Relay-Events
```

Monitor: `notification/monitor.stdout.txt`

---

## notification_proxy

- **15 Observe-Namen** registriert (Phase 1 + Phase 2 nach Reconnect)
- **`SUMMARY_relay_events=0`** — HomePod mini sendet bei USB-Reconnect **keine** `RelayNotification` für `host_attached`/`host_detached`
- Transport wird stattdessen über **USBMux ADNCI** und Socket-Verlust erkannt (`usb_reconnect_monitor.c`)

**Vergleich:** Reboot lieferte 5 Events; Rename ≥1; USB-Reconnect 0.

---

## Lockdown (Wert-Diff `(global)`, manuell)

| Key | before (19:37) | after Reconnect (19:40 / 19:44) |
|-----|----------------|----------------------------------|
| `HostAttached` | true | true |
| `TrustedHostAttached` | true | true |
| `BootSessionID` | `<UUID>` | `<UUID>` **Δ** |
| `TimeIntervalSince1970` | 1783712220.98 | 1783712627.82 (Pass1+2 stabil) |

Der Nachlauf `./tools/run_lockdown_domain_sweep.sh after_usb_reconnect` bestätigt den **neuen** BootSessionID-Wert (Pass1 = Pass2 = identisch).

---

## Phase-3-Hinweis (`session_failed`)

**Hinweis:** Phase 3 im ersten Lauf → `session_failed` (zu kurz nach Monitor). Lösung: 10–30 s warten, dann `./tools/run_lockdown_domain_sweep.sh after_usb_reconnect` (wie von dir ausgeführt). Skript hat jetzt `SETTLE_AFTER` + Retry eingebaut.

---

## Vergleichsmatrix (alle Szenarien)

| Kanal | baseline | device_rename | reboot | usb_reconnect |
|-------|----------|---------------|--------|---------------|
| Notification Events | 0 | ≥1 | 5 | **0** |
| Transport Disconnect | nein | nein | ja | **ja (USB)** |
| Lockdown BootSessionID | — | — | Δ | **Δ** |
| PersonalizationNonce | stabil | stabil | geändert | **stabil** |
| installation_proxy | stabil | stabil | stabil | **stabil** |

---

## PersonalizationNonce

- before: `3eb066e98ed95cb0…`
- after:  `3eb066e98ed95cb0…` (identisch)
