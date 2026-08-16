# UVDM Legitimate Client – Phase 3.1 (Entitlement Audit)

## Ergebnis

Auf installiertem Consumer-macOS **26.2 (25C56)** gibt es **keinen** Apple-signierten Userspace-Client mit dem Entitlement

`com.apple.private.AppleUVDMUserClient.access`.

Damit existiert **kein berechtigter Client** für `AppleUVDMUserClient`-Open unter Admin+Entitlement auf diesem System.

Detailbericht und Rohdaten:

- [`artifacts/uvdm_legitimate_client_phase31/REPORT.md`](../artifacts/uvdm_legitimate_client_phase31/REPORT.md)
- [`artifacts/uvdm_legitimate_client_phase31/candidates.csv`](../artifacts/uvdm_legitimate_client_phase31/candidates.csv)
- [`artifacts/uvdm_legitimate_client_phase31/entitlements/`](../artifacts/uvdm_legitimate_client_phase31/entitlements/)

## Was gesucht wurde

| Merkmal | Ergebnis |
|---------|----------|
| Entitlement `com.apple.private.AppleUVDMUserClient.access` | 0 Userspace-Holder (1933 codesign-Scans) |
| Strings `AppleUVDMLib` / `AppleUVDMEndpoint` / `AppleUVDMUserClient` | Nur `AppleUVDMLib.plugin` (Mach-O) |
| UUID `<UUID>` | Nur in UVDMLib `Info.plist` (CFPlugInTypes) |
| UUID `<UUID>` | Generische IOKit-CFPlugIn-ID; kein UVDM-spezifischer Treffer |
| `IOCreatePlugInInterfaceForService` | Ubiquitär; kein Pairing mit UVDM-Type-UUID |
| DSC-Strings (Entitlement/Lib/UUIDs) | 0 |

Untersuchte Wurzeln u. a.: `/System/Library`, `/usr/libexec`, `/usr/sbin`, `/Applications`, `/System/Applications`, CoreServices, PrivateFrameworks, Frameworks, LaunchDaemons, LaunchAgents.

## Einziger relevante Userspace-Surface

**Pfad:**  
`/System/Library/Extensions/AppleUVDM.kext/Contents/PlugIns/AppleUVDMLib.plugin/Contents/MacOS/AppleUVDMLib`

| Feld | Wert |
|------|------|
| Bundle-ID | `com.apple.driver.AppleUVDMLib` |
| Prozessname | n/a (CFPlugIn, lädt in den Caller) |
| Startmechanismus | IOKit CFPlugIn auf Provider `AppleUVDMEndpointInterface` |
| Team-ID | not set |
| Signatur | Apple Software Signing |
| UVDM-Entitlement | **nein** |

Das Plugin ist die API-Schicht (open/close/access/stream/transport/lockBus-Selektoren). Der **Caller** bräuchte das private Entitlement – und genau dieser Caller fehlt auf Consumer-macOS.

## Klassifikation (Kurz)

1. **Exakter Entitlement-Treffer:** keiner  
2. **AppleUVDMLib / Interface-UUID:** `AppleUVDMLib.plugin` (+ Info.plist)  
3. **Allgemein UVDM/USB-C:** LightningAdapter (Protocol 9), CoreAnalytics, UVDM-Kexts, USB-C-Daemons ohne UVDM-Ent  
4. **Falschpositiv:** allein `BDD21D9A-…` bzw. allein `IOCreatePlugInInterfaceForService`

## Live-Policy

In Phase 3.1 wurden **keine** UVDM-Live-Schreibaufrufe durchgeführt.

## Antwort auf die Missionsfragen

**Existiert ein berechtigter Client auf Consumer-macOS?**  
Nein.

**Wenn ja: Pfad, Bundle-ID, Prozess, Start?**  
Nicht anwendbar.

**Wenn nein: intern / Restore / Produktion?**  
Ja – der Client ist auf dieser Consumer-Installation nicht ausgeliefert. Der Entitlement-String dient im Kernel nur als Gate; ein Holder-Binary ist hier nicht vorhanden. Erwartung: interne Apple-Systeme, Restore-Images oder Produktionswerkzeuge.
