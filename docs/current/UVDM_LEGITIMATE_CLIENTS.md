# UVDM Legitimate Clients

**Mission:** UVDM-RE-001 · nur statische Suche  
**Frage:** Wer darf `AppleUVDMUserClient` öffnen / `AppleUVDMLib.plugin` nutzen?

---

## Kurzfazit

Auf dem untersuchten Consumer-macOS (**26.x**, Platform 26) wurde **kein** Userspace-Binary gefunden, das

- `com.apple.private.AppleUVDMUserClient.access` in den Codesign-Entitlements trägt, oder  
- die Strings `AppleUVDMLib`, `10903A4F-…`, `BDD21D9A-…`, `AppleUVDMUserClient.access` enthält.

`ipsw dyld str` auf `dyld_shared_cache_arm64e` lieferte **keine Treffer** für diese Strings.

→ **Legitimer Apple-Client: UNBEKANNT** (nicht in Customer-DSC / gescannten Pfaden).  
Wahrscheinlich nur in internen/Factory-/Diag-Tools oder nicht-öffentlich signierten Builds — **HYPOTHESE**.

CSV: `artifacts/uvdm_client_candidates.csv`

---

## 1. Positiv belegter „Client“: das Plugin selbst

| Feld | Wert | Status |
|------|------|--------|
| Pfad | `/System/Library/Extensions/AppleUVDM.kext/Contents/PlugIns/AppleUVDMLib.plugin/Contents/MacOS/AppleUVDMLib` | BELEGT |
| Bundle ID | `com.apple.driver.AppleUVDMLib` | BELEGT Info.plist |
| Signatur | Software Signing → Apple Code Signing CA → Apple Root CA; TeamIdentifier=not set; Platform=26 | BELEGT `codesign -dvvv` |
| Entitlements | leer / keine UVDM-Entitlement (Plugin braucht sie nicht selbst) | BELEGT |
| Imports | `IOServiceOpen`, `IOConnectCall*`, CFPlugIn* | BELEGT |
| Relevanz | Implementiert den offiziellen Endpoint-Callpath | BELEGT |

---

## 2. Negativscan (Methode)

| Suche | Ergebnis | Status |
|-------|----------|--------|
| `rg -a` PrivateFrameworks / libexec / CoreServices auf Entitlement-/UUID-Strings | nur Plugin-Info.plist + Plugin-Binary | BELEGT leer sonst |
| `ipsw dyld str` DSC: `AppleUVDM`, `AppleUVDMUserClient.access`, `10903A4F-…`, `BDD21D9A`, `IECS Protocol` | keine Ausgaben | BELEGT (keine DSC-Refs) |
| `codesign --entitlements` Stichprobe usbctelemetryd / usbcupdater / usbpowerd / uarp* | kein `AppleUVDM*` | BELEGT |
| `codesign --entitlements` Walk ≈97373 Dateien unter libexec/CoreServices/PrivateFrameworks/sbin/Frameworks | **0** Holder von `AppleUVDM*` | BELEGT (2026-08-02) |
| Kernel-String `com.apple.private.AppleUVDMUserClient.access` | vorhanden | BELEGT |

---

## 3. Rollen-Kandidaten (nur Namens-/Protokoll-Nähe)

Kernel-Protokollnamen legen Charger-FW/Telemetry nahe — **ohne** String-/Entitlement-Treffer nur **HYPOTHESE**:

| Pfad | Bundle ID | UVDM-Entitlement | UVDM-Strings | Begründung |
|------|-----------|------------------|--------------|------------|
| `/usr/libexec/usbctelemetryd` | `com.apple.usbctelemetryd` | nein | nein | Name ≈ „Charger Telemetry Update“ (Protocol ID 3) |
| `/usr/libexec/usbcupdater` | `com.apple.usbcupdater` | nein | nein | Name ≈ „Charger FW Update Protocol“ (ID 2) |
| `/usr/libexec/usbpowerd` | `com.apple.usbpowerd` | nein | nein | USB-C Power-Nachbarschaft |
| `/usr/libexec/uarpd` u. a. | `com.apple.uarpd` | nein | nein | Accessory-Update-Ökosystem; andere Transports |

Alle: Apple platform binary, `TeamIdentifier=not set`.

---

## 4. Was ein legitimer Client brauchen würde (Rekonstruktion)

| Anforderung | Quelle | Status |
|-------------|--------|--------|
| Entitlement `com.apple.private.AppleUVDMUserClient.access` | Kernel-String + `IOUserClientEntitlements` | BELEGT Anforderung |
| Admin/root (zusätzlich) | „admin priviledge!“-String | STARKE INFERENZ |
| IOCFPlugIn auf `AppleUVDMEndpoint` mit UUID `10903A4F-…` | Registry + Info.plist | BELEGT API-Pfad |
| Optional QueryInterface `BDD21D9A-…` | Lib Disasm | BELEGT |

---

## 5. Offene Arbeit

- Interne Apple-Tools / Diag-Images / Factory-Bundles scannen  
- Kernelcollection-Disasm: welche Prozesse historisch öffnen (keine Runtime-Hooks hier)  
- Launchd-Jobs mit versteckten Entitlements in Cryptexen außerhalb DSC  
