# Phase 3.1 – AppleUVDM Legitimate Client Entitlement Audit

**Host:** macOS 26.2 (25C56)  
**Datum:** 2026-08-02  
**Scope:** Consumer-macOS-Install (kein Restore-Image, kein Factory-Tooling)  
**Policy:** Statische Analyse + codesign; **keine** UVDM-Live-Schreibaufrufe

## Kurzantwort

**Nein – auf diesem Consumer-macOS existiert kein berechtigter Userspace-Client** mit `com.apple.private.AppleUVDMUserClient.access`.

Der einzige shippable Userspace-Surface ist `AppleUVDMLib.plugin` (API-Wrapper ohne UVDM-Entitlement). Der Entitlement-String existiert im Kernel als `IOUserClientEntitlements`-Gate. Ein Client mit dem Entitlement ist auf dieser Installation nicht vorhanden und liegt sehr wahrscheinlich nur auf internen Apple-Systemen, Restore-Images oder Produktionswerkzeugen.

## Methode

1. String-/UUID-Suche in den geforderten Systempfaden (`rg` + gezielte `find`).
2. Mach-O-Erkennung (~4815 Binaries in `logs/macho_list.txt`).
3. Needle-Scan in Mach-O-Inhalten → nur Treffer: `AppleUVDMLib` (enthält auch `AppleUVDMEndpoint`).
4. `codesign -d --entitlements :-` auf 1933 Prioritäts-Targets (libexec, sbin, PlugIns, XPC, USB/UVDM-Pfade) → `has_uvdm_entitlement=NO` überall.
5. DSC (`ipsw dyld str`): 0 Treffer für Entitlement / Lib / UC / Endpoint / Interface-UUIDs in dyld_shared_cache.
6. LaunchDaemon/Agent-Namen und CoreAnalytics/Lightning-Plists geprüft.

**Keine Live-UVDM-Schreibaufrufe** in dieser Phase.

## Scan-Zahlen

| Metrik | Wert |
|--------|------|
| Mach-O-Kandidaten gelistet | 4815 |
| Mach-O mit UVDM-Needles | 1 (`AppleUVDMLib`) |
| codesign Entitlement-Scans | 1933 |
| Exakte Entitlement-Treffer (Klasse 1) | **0** |
| DSC Entitlement/Lib/UUID | **0** |
| Launchd-Jobs mit „UVDM“ im Namen | 0 |

## Klassifikation

### Klasse 1 – Exakter Entitlement-Treffer

**Keine.**

Kein Apple-signiertes Userspace-Mach-O auf der Install trägt `com.apple.private.AppleUVDMUserClient.access`.

### Klasse 2 – Referenz auf AppleUVDMLib / Interface-UUID

| Pfad | Identifier | Team-ID | Authority | Entitlement |
|------|------------|---------|-----------|-------------|
| `/System/Library/Extensions/AppleUVDM.kext/Contents/PlugIns/AppleUVDMLib.plugin/Contents/MacOS/AppleUVDMLib` | `com.apple.driver.AppleUVDMLib` | not set | Software Signing → Apple CSCA → Apple Root CA | **nein** (leerer Entitlement-Blob) |

- Format: thin arm64e Bundle
- CFPlugIn Factory: `<UUID>` → `AppleUVDMLibFactory`
- CFPlugIn Type: `<UUID>`
- Personality: `IOProviderClass = AppleUVDMEndpointInterface`
- Imports: `IOServiceOpen`, `IOConnectCallScalarMethod` / `IOConnectCallStructMethod` (kein spezieller UVDM-Caller auf dem System gefunden, der Type-UUID + Entitlement kombiniert)
- SDK-Build-Tag in Info.plist: `macosx26.2.internal` (internes SDK, ausgeliefertes Consumer-Binary)

**Startmechanismus:** Wird per IOKit CFPlugIn (`IOCreatePlugInInterfaceForService` / `CFPlugIn`) in den Prozess des *Callers* geladen – kein eigener Daemon/LaunchJob.

### Klasse 3 – Allgemeine UVDM-/USB-C-Referenz

| Objekt | Rolle |
|--------|--------|
| `AppleUVDM.kext` / `AppleUVDMDriver.kext` (KernelCollection) | Endpoint/UC/Ace; Entitlement-String = Gate-Property, kein Client |
| `AppleUSBLightningAdapter.kext` Info.plist | Match auf `AppleUVDMEndpoint`, Protocol ID **9** (≠ HomePod Protocol ID 4) |
| CoreAnalytics `defaultConfig.json` | Telemetrie-Event `…AppleUVDM.published` |
| `usbctelemetryd` / `usbcupdater` / `usbpowerd` | USB-C-Nähe; codesign ohne UVDM-Entitlement, ohne UVDM-Needles |

### Klasse 4 – Falschpositiv

| Needle | Begründung |
|--------|------------|
| `<UUID>` | Generische `kIOCFPlugInInterfaceID`; 0 Treffer im scoped Mach-O-Scan; allein nicht UVDM-spezifisch |
| `IOCreatePlugInInterfaceForService` | Ubiquitäre IOKit-API; kein Binary paart sie mit Type-UUID `10903A4F-…` |

## Entitlement-Dumps

Verzeichnis: `entitlements/`

- `AppleUVDMLib.ent.xml` — leer (kein Entitlement-Blob)
- Weitere dumps aus dem 1933er codesign-Pass (Prioritäts-Targets); keiner enthält das UVDM-Entitlement

## CSV

`candidates.csv` — klassifizierte Kandidaten (Klassen 2–4; Klasse 1 leer).

## Schlussfolgerung

| Frage | Antwort |
|-------|---------|
| Existiert ein berechtigter Client auf Consumer-macOS? | **Nein** |
| Pfad / Bundle-ID / Prozess / Start? | n/a — kein Holder |
| Wo dann? | Sehr wahrscheinlich nur interne Apple-Builds, Restore-Images oder Factory/Produktions-Tools. Auf Consumer-macOS bleibt nur die API-Bibliothek `AppleUVDMLib` ohne Privilegien; der Caller müsste das private Entitlement mitbringen, das hier nirgends ausgeliefert ist. |

## Artefakte

```
artifacts/uvdm_legitimate_client_phase31/
  REPORT.md
  candidates.csv
  entitlements/
  logs/   (macho_list, codesign_scan_raw, dsc_*, rg_*, hits_*)
docs/UVDM_LEGITIMATE_CLIENT_PHASE31.md
```
