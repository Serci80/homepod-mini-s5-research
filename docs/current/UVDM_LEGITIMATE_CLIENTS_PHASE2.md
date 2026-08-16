# UVDM Legitimate Clients — Phase 2

Erweitert Phase 1 um Kernel-Sicht. **Keine** neuen Consumer-Treffer.

## Suchmatrix (statisch)

| Kriterium | Ergebnis |
|-----------|----------|
| Entitlement `com.apple.private.AppleUVDMUserClient.access` in Userspace | 0 Holder (≈97k codesign + DSC `ipsw dyld str`) |
| Strings Factory/Interface UUID / AppleUVDMLib | nur Plugin |
| Kernel Open-Anforderung | **Admin/root** via `clientHasPrivilege("root")` — BELEGT |
| Zusätzlich Entitlement-Property nach `start` | BELEGT gesetzt; Client muss Entitlement für IOKit-UC-Policy tragen — STARKE INFERENZ |

## Kandidaten

| Pfad | Bundle | Entitlement | Status |
|------|--------|-------------|--------|
| AppleUVDMLib.plugin | `com.apple.driver.AppleUVDMLib` | nein (API) | **BELEGT** Implementierung |
| usbctelemetryd / usbcupdater / usbpowerd | com.apple.usb* | nein | **KANDIDAT** (Protokollnamen-Nähe) |
| Beliebiger nicht-root Prozess | — | — | **AUSGESCHLOSSEN** für Open (Admin-Check) |
| Unbekanntes internes Diag-Tool | — | vermutlich ja + root | **HYPOTHESE** / nicht gefunden |

CSV: `artifacts/legitimate_client_candidates_phase2.csv`

## Fazit

Ein legitimer, auf dem System vorhandener Apple-Client bleibt **ungefunden**. Der Kanal erfordert mindestens **Admin-Privileg** zum Open; das private Entitlement ist im Kernel als UC-Property verdrahtet.

## Phase 3 Nachtrag (2026-08-02)

Siehe `artifacts/client_hunt_20260802/REPORT.md`.

- DSC Entitlement-String-Count: **0**
- In-kernel Match: `AppleUSBLightningAdapter` → `AppleUVDMEndpoint` mit **Protocol ID 9** (HomePod: **4**) — kein HomePod-Pfad
- CoreAnalytics: nur Publish-Telemetrie, kein UserClient
- USB-Daemons: ohne UVDM-Entitlement
