# MISSION PHASE 2.2 – AppleUVDM Client Hunt

**Datum:** 2026-08-02  
**Host:** macOS 26.2 (25C56) · DSC `dyld_shared_cache_arm64e`  
**Artefakte:** `artifacts/uvdm_client_hunt_phase22/`  
**Bezug:** Phase 2.1 Dispatch (`artifacts/uvdm_dispatch_phase21/`), Prior Client-Hunts (`artifacts/client_hunt_20260802/`, `docs/UVDM_LEGITIMATE_CLIENTS_PHASE2.md`)

---

## Kurzfazit

**Kein Apple-Prozess und kein Framework** auf diesem Consumer-System hält `com.apple.private.AppleUVDMUserClient.access`.  
Die einzige Userspace-Oberfläche ist **`AppleUVDMLib.plugin`** (API-Wrapper ohne eigenes UVDM-Entitlement). Open bleibt ohne privaten Holder + Admin blockiert (`0xe00002c1` / `0xe00002c2`).

---

## 1. dyld_shared_cache-Suche

Methode: `ipsw dyld str` auf Cryptex-DSC.

| Suchstring | Treffer |
|------------|---------|
| `com.apple.private.AppleUVDMUserClient.access` | **0** |
| `AppleUVDMUserClient` | **0** |
| `AppleUVDMEndpoint` | **0** |
| `getTransportParameters` | **0** |
| `AppleUVDMLib` / Factory-UUID / Interface-UUID | **0** |
| `writeAccess` / `writeStream` | nur **False Positives** (Metal, Foundation, CFNetwork, …) |
| `IOConnectCallMethod` | generisch / irrelevant (Lib nutzt Scalar/Struct-Varianten) |

Roh: `dsc_str_all.txt`, `dsc_str_batch.txt`.

**Schluss:** UVDM-Client-Code liegt **nicht** im Shared Cache; kein Framework/Daemon im DSC referenziert die UC-API.

---

## 2. Entitlement-Holder

| Methode | Ergebnis |
|---------|----------|
| Bytescan `com.apple.private.AppleUVDMUserClient.access` unter `/usr/libexec`, Extensions, PrivateFrameworks, CoreServices | **0** Mach-O-Holder |
| UUID/Factory-Bytescan | nur `AppleUVDMLib.plugin` (+ Info.plist) |
| Factory/Interface-UUID `rg` unter `/System` `/usr` | nur Plugin |
| Prior ≈97k codesign + Phase-3-Hunt | **0** Userspace-Holder |
| USB-Daemons (`usbctelemetryd`, `usbcupdater`, `usbpowerd`, …) | **kein** UVDM-Entitlement |

`rg_entitlement_files.txt` enthält nur Research-/Cursor-Checkpoint-Noise — **kein** System-Binary.

---

## 3. Dokumentation der gefundenen Akteure

### 3.1 Userspace-API (einzige auf dem System)

| Feld | Wert |
|------|------|
| **Prozessname** | *keiner* — Lib wird in den Caller geladen |
| **Framework / Bundle** | CFPlugIn `AppleUVDMLib.plugin` |
| **Pfad** | `/System/Library/Extensions/AppleUVDM.kext/Contents/PlugIns/AppleUVDMLib.plugin` |
| **Bundle Identifier** | `com.apple.driver.AppleUVDMLib` |
| **XPC-Service** | **keiner** |
| **Entitlements** | **kein** UVDM-Entitlement (Caller muss `com.apple.private.AppleUVDMUserClient.access` tragen) |
| **Provider** | Personality `IOProviderClass` = `AppleUVDMEndpointInterface` |
| **Factory UUID** | `<UUID>` → `AppleUVDMLibFactory` |
| **Interface UUID** | `<UUID>` |
| **IOKit** | `IOServiceOpen` → `AppleUVDMUserClient`; Calls via `IOConnectCallScalarMethod` / `IOConnectCallStructMethod` |

Exports (API-Selectoren der Lib-VTable):  
`openEndpoint`, `closeEndpoint`, `readAccess`, `readStream`, `writeAccess`, `writeStream`, `getTransportParameters`, `lockBus`, `unlockBus`.

### 3.2 In-Kernel-Konsument (kein Userspace-Entitlement)

| Feld | Wert |
|------|------|
| **Prozessname** | n/a (Kext) |
| **Kext** | `AppleUSBLightningAdapter` |
| **Match** | Provider `AppleUVDMEndpoint`, Protocol ID **9** |
| **HomePod?** | **nein** (HomePod DataEP = Protocol ID **4**) |

### 3.3 Ausgeschieden

| Kandidat | Grund |
|----------|--------|
| `usbctelemetryd` / `usbcupdater` / `usbpowerd` | keine UVDM-Strings/Entitlement |
| CoreAnalytics | nur Event-Publish `…AppleUVDM.published` |
| Beliebiger DSC-Framework-Pfad | 0 Treffer |

### 3.4 Hypothese (nicht gefunden)

Internes Apple-Diag-/Factory-Tool mit **root** + `com.apple.private.AppleUVDMUserClient.access` — auf Consumer-macOS **nicht** ausgeliefert.

---

## 4. Lib → UserClient Selector-Map (BELEGT, Disasm)

Quelle: Live-`AppleUVDMLib` + Abgleich Phase 2.1 Kernel-Dispatch.

| UC-Sel | Lib-Methode | Call-API | inputCnt / Struktur | Im Kernel-Dispatch (2.1)? |
|-------:|-------------|---------|---------------------|---------------------------|
| **0** | `openEndpoint` | Scalar | 0 | ja `_open` |
| **1** | `closeEndpoint` | Scalar | 0 | ja `_close` |
| **2** | `readAccess` | Scalar | 3 in / 2 out | ja |
| **3** | `readStream` | Scalar | 4 in / 2 out | ja |
| **4** | `writeAccess` | Scalar | 3 in / 1 out | ja |
| **5** | `writeStream` | Scalar | 3 in / 1 out | ja |
| **6** | `getTransportParameters` | Struct | outSize init **4** | ja |
| **7** | `lockBus` | Scalar | **1** (ull) | **nein** — Array nur 0–6 |
| **7** | `unlockBus` | Scalar | **0** | **nein** — gleicher Sel, andere inputCnt |

**Mismatch (wichtig):** UVDMLib ruft `lockBus`/`unlockBus` mit Selektor **7** auf; `AppleUVDMUserClient::externalMethod` dispatcht nur **7 Einträge (0–6)**. Selektor 7 ist damit auf aktuellem UC **außerhalb** des Arrays → erwartbar `unsupported` / BadArgument. Lock-Methoden existieren im Kernel als Methoden, sind aber **nicht** im External-Dispatch verdrahtet (Phase 2.1).

Disasm-Artefakte: `lib_openEndpoint.txt`, `lib_writeAccess.txt`, `lib_getTransport.txt`, `lib_lockBus.txt`, `lib_writeStream2.txt`, …

---

## 5. Rekonstruierte Aufrufreihenfolge

Kein Apple-Prozess mit Beobachtung einer Live-Sequenz gefunden. Rekonstruktion aus **CFPlugIn-Lifecycle + Lib-Disasm + Kernel-Gates** (logische Legitimate-Sequenz):

```
Registry: AppleUVDMEndpoint (DataEP*)
    │
    ▼
IOCreatePlugInInterfaceForService(…, UUID 10903A4F-…)
    → lädt AppleUVDMLib.plugin / Factory C9269529-…
    │
    ▼
IOCFPlugIn::start
    → IOServiceOpen(endpoint, type=0) → AppleUVDMUserClient
       Gates: Admin(root) + Entitlement-Property + Provider
    │
    ▼
openEndpoint                    → sel 0   (_open)
    │
    ├─► getTransportParameters  → sel 6   (Struct, read-only, oft zuerst sinnvoll)
    │
    ├─► lockBus                 → sel 7   ⚠ Lib≠Kernel-Dispatch (aktuell tot)
    │
    ├─► writeAccess / readAccess     → sel 4 / 2
    ├─► writeStream / readStream     → sel 5 / 3
    │     (Access vs Stream parallel, kein festes writeAccess→writeStream→transferData)
    │
    ├─► unlockBus               → sel 7   ⚠ wie lockBus
    │
    ▼
closeEndpoint                   → sel 1
```

**Nicht** beobachtet: XPC-Daemon, LaunchAgent oder DSC-Framework, der diese Kette fährt.

Live-Blocker unverändert:

| Open als | Ergebnis |
|----------|----------|
| uid=501 | `0xe00002c2` BadArgument |
| uid=0 ohne Entitlement | `0xe00002c1` NotPrivileged |
| Protocol statt Endpoint | `0xe00002c7` unsupported |
| CFPlugIn ohne Entitlement | `0xe00002be` |

---

## 6. Was Phase 2.2 schließt

| Frage | Antwort |
|-------|---------|
| Welcher Apple-Prozess hat das Entitlement? | **Keiner** auf Consumer-macOS |
| Welches Framework? | **Keines** im DSC; nur **AppleUVDMLib.plugin** als API |
| Welcher XPC-Service? | **Keiner** |
| Selector-Reihenfolge rekonstruierbar? | **Ja** aus Lib (s. §4–5), nicht aus einem gefundenen Client-Binary |
| Nächster Engpass | Entitlement nur in internen/gestrippten Builds → Userspace-Write-Pfad auf diesem Host **tot** ohne Apple-internal Client |

---

## 7. Artefaktindex

| Datei | Inhalt |
|-------|--------|
| `dsc_str_all.txt` / `dsc_str_batch.txt` | DSC-String-Suchen |
| `byte_scan_hits.txt` | Bytescan UUID/Factory |
| `plugin_Info.plist.txt` | Bundle-Metadaten |
| `plugin_entitlements.txt` | codesign (kein UVDM-Ent) |
| `plugin_nm_exports.txt` | Exports |
| `lib_*.txt` | Disasm Selector-Mapping |
| `codesign_candidates.txt` | USB-/Power-Daemons ohne UVDM-Ent |
| `rg_factory_*.txt` / `rg_iface_uuid.txt` | UUID-Referenzen nur Plugin |

---

## Fazit

Phase 2.2 bestätigt und verschärft die Prior-Hunts: **Consumer-macOS liefert keinen berechtigten UVDM-UserClient-Client.** Die dokumentierbare Legitimate-Oberfläche ist ausschließlich **`com.apple.driver.AppleUVDMLib`** (CFPlugIn). Die Selector-Kette `open → getTransportParameters → writeAccess/writeStream → …` ist aus der Lib rekonstruierbar; `lockBus`/`unlockBus` (Sel 7) kollidieren mit dem aktuellen Kernel-Dispatch (0–6).
