# Restore-Pfad-Analyse — HomePod mini (`AudioAccessory5,1`)

**Scope:** Nur Lesen — Erkennung, Auswahl und Vorbereitung eines öffentlichen Restore-IPSW durch macOS.  
**Kein** Restore gestartet, kein Image erzeugt/signiert, keine Gerätebefehle.

**Quellen:**

- `/Library/Apple/.../MobileDevice.framework` (statische Strings/Symbole)
- `/System/Library/PrivateFrameworks/AMPDevices.framework` (`AMPDeviceDiscoveryAgent`, `AMPDevicesAgent`)
- Trace-Logs: `~/Desktop/homepod_trace_20260711_124904`
- Öffentliche IPSW-Metadaten: `AudioAccessory5,1_26.5_23L471_Restore.ipsw` (nur `BuildManifest.plist` + `Restore.plist` per HTTP-Range)
- api.ipsw.me / TheAppleWiki USB-PIDs / bestehende LunaPod-Docs

---

## Kurzfazit

macOS erkennt den HomePod mini im **Normalbetrieb** als `AMRestorableDevice` im Zustand **`BootedOS`** (USB-PID **`0x12b0`**, ProductType `AudioAccessory5,1`). Die offizielle Firmware ist das signierte IPSW `AudioAccessory5,1_*_Restore.ipsw`. Matching läuft über **ProductType**, **BoardConfig `b520ap` / `B520AP`**, **CPID `0x8006`**, **BDID `0x22`** und die gepackte ID **`0x22008006`** in `Restore.plist` für DFU-/Recovery-Listen.

**DFU** ist in Host-Frameworks und im IPSW **als Stufe des Restore-Stacks benannt** (iBSS/iBEC unter `Firmware/dfu/`, `AMDFUModeDevice`, Discovery vieler Apple-DFU-PIDs). Für HomePod mini ist ein **öffentlich dokumentierter, manuell erreichbarer DFU-USB-Zustand nicht beschrieben**; lokale Beobachtung blieb durchgängig bei `0x12b0` / BootedOS.

Fehlende Übergänge (**T1–T7**) und Kennungen (**K1–K12**) sind in [`IPSW_ANALYSIS.md` §1b](IPSW_ANALYSIS.md) markiert (u. a. kein HomePod-DFU/Recovery-USB-PID, kein ApNonce-Literal, unklare BootedOS→DFU-Kette).

---

## 1. Zuständige Apple-Prozesse (Host)

| Prozess / Komponente | Rolle im Restore-Pfad |
|----------------------|------------------------|
| **usbmuxd** | USB-Mux; Gerät erscheinen lassen |
| **AMPDeviceDiscoveryAgent** | Entdeckt Restorable-/DFU-Geräte; `handleRestorableDeviceEvent`; startet DFU-Discovery (VID `0x05ac`, diverse PIDs) |
| **AMPDevicesAgent** | Update/Restore-State-Machine („Using MobileRestore state machine“); IPSW-Optionen; wartet auf DFU→Recovery→Restore-Übergänge |
| **MobileDevice.framework** | `AMRestorableDevice*`, Mode-Proxies (`AMBootedOS` / `AMRecovery` / `AMDFU` / `AMRestore`), IPSW-Unpack, `BuildManifest`/`Restore.plist`-Laden, AuthInstall/Personalization |
| **MobileDeviceUpdater** | On-Demand Host-Support; sieht `BootedOS mode device connected` (nicht zwingend Firmware-Flash) |
| **deviceinterfaced** / **TADFUTransport*** | XPC-Transport für DFU-Discovery-Callbacks |
| **Finder / Apple Devices UI** | Nutzeroberfläche „Wiederherstellen“; ruft AMPDevices/MobileDevice auf (kein separates HomePod-UI-Binary gefunden) |

Trace-Beleg (BootedOS, kein Restore-Start):

```
MobileDeviceUpdater: BootedOS mode device connected
AMPDeviceDiscoveryAgent: kAMDeviceAttached … product ID = 0x12b0
AMPDeviceDiscoveryAgent: ignoring kAMDeviceAttached … unsupported device class "AudioAccessory"
AMPDeviceDiscoveryAgent: handleRestorableDeviceEvent: ATTACHED BootedOS AudioAccessory <AMRestorableDevice …>
AMPDeviceDiscoveryAgent: productType = AudioAccessory5,1, deviceClass = AudioAccessory
```

Hinweis: Die normale `AMDevice`-Attach-Pipeline **ignoriert** `AudioAccessory` für Music/Sync; der **Restorable**-Pfad behandelt dieselbe Klasse trotzdem.

---

## 2. Öffentliches IPSW — Erkennung & Auswahl

### 2.1 Katalog (api.ipsw.me)

| Feld | Wert (Beispiel <REDACTED_NAME>-Build) |
|------|-------------------------------|
| Identifier | `AudioAccessory5,1` |
| Name | HomePod mini |
| BoardConfig | `B520AP` |
| Platform | `t8006` |
| CPID | `32774` (`0x8006`) |
| BDID | `34` (`0x22`) |
| Datei | `AudioAccessory5,1_26.5_23L471_Restore.ipsw` |
| Version / Build | audioOS **26.5** / **23L471** |
| Signiert | ja (Stand Abruf) |
| Größe / SHA1 | ~3,9 GiB / `41d5c0b9cee06eb7f78b3ad05542b35699397d89` |

CDN-URL-Muster:  
`https://updates.cdn-apple.com/.../AudioAccessory5,1_<ver>_<build>_Restore.ipsw`

### 2.2 Host-seitige IPSW-Vorbereitung (ohne Ausführen)

MobileDevice-Strings beschreiben die Vorbereitungsschritte:

1. IPSW-URL/Pfad annehmen (`Can't unzip NULL IPSW URL`)
2. Temporär entpacken (`Unzipping IPSW`, `IPSWLazyUnzip`, `Found IPSW restore bundle path`)
3. Metadaten laden: `BuildManifest.plist` und/oder `Restore/BuildManifest.plist`, plus `Restore.plist`
4. Variante wählen (Erase / Upgrade / Recovery) anhand Gerätezustand + Optionen
5. System-Restore-Image + Trust-Cache auflösen (`AMBootedOSResolveSystemRestoreImageOptions`, `…TrustCacheOptions`)
6. AuthInstall / Personalization (Tickets) — erst bei echtem Restore

**Abbruchkriterium dieser Analyse:** vor Schritt „PerformRestore“ / Nutzerklick.

### 2.3 Manifest-Inhalt `23L471` (gelesen)

**`BuildManifest.plist`**

| Feld | Wert |
|------|------|
| ProductVersion | `26.5` |
| ProductBuildVersion | `23L471` |
| SupportedProductTypes | **`[AudioAccessory5,1]`** nur |

Drei **BuildIdentities**, alle `DeviceClass = b520ap`, `Ap,ProductType = AudioAccessory5,1`, `Ap,SDKPlatform = appletvos`, `Ap,Target = B520AP`, `Ap,TargetType = b520`, `Ap,OSLongVersion = 23.12.471.0.0,0`:

| Variant | RestoreBehavior | Zweck |
|---------|-----------------|-------|
| Customer Erase Install (IPSW) | Erase | Voll-Restore / Löschen |
| Customer Upgrade Install (IPSW) | Update | Update-Restore |
| Recovery Customer Install | Erase | Recovery-OS-Pfad (`Ap,OSReleaseType = Darwin Recovery`) |

DFU-relevante Manifest-Pfade (alle Identities mit iBSS/iBEC):

- `Firmware/dfu/iBSS.b520.RELEASE.im4p`
- `Firmware/dfu/iBEC.b520.RELEASE.im4p`

Weitere typische Komponenten (Erase/Upgrade): LLB, iBoot, SEP, DeviceTree, KernelCache, RestoreRamDisk, OS (`*.dmg.aea`).

**`Restore.plist`**

```json
DeviceMap: [{
  "BDID": 34,          // 0x22
  "BoardConfig": "b520ap",
  "CPID": 32774,       // 0x8006
  "Platform": "t8006",
  "SCEP": 0,
  "SDOM": 1
}]
SupportedProductTypes: ["AudioAccessory5,1"]
SupportedProductTypeIDs: {
  "DFU":      [570458118],   // 0x22008006 = (BDID<<24)|CPID
  "Recovery": [570458118]
}
SystemRestoreImageFileSystems: { "<dmg.aea>": "APFS", ... }
ProductVersion / ProductBuildVersion: 26.5 / 23L471
```

Die Zahl **`570458118` (`0x22008006`)** ist **kein USB-PID**, sondern die Host-seitige Produkttyp-ID aus Board+Chip für DFU-/Recovery-Matching.

Abgleich Live-Gerät (Lockdown-Inventar): `RestoreLongVersion = 23.12.471.0.0,0` ≡ `Ap,OSLongVersion` im Manifest.

---

## 3. Board- / Chip-Zuordnungen (drei Schichten)

| Quelle | Board / Target | Chip / Platform | BoardID | ProductType |
|--------|----------------|-----------------|---------|-------------|
| IPSW `Restore.plist` DeviceMap | `b520ap` | `t8006` / CPID `0x8006` | BDID `0x22` | — |
| IPSW `BuildManifest` | `Ap,Target=B520AP`, DeviceClass `b520ap` | (via DeviceMap) | — | `AudioAccessory5,1` |
| MobileDevice Geräte-Tabelle | — | ChipID `0x8006` | BoardID `0x22` | `AudioAccessory5,1`, SDKPlatform **`appletvos`** |
| api.ipsw.me / ipswdl | `B520AP` | `t8006` / `0x8006` | `0x22` | `AudioAccessory5,1` |
| USB (Normal) | — | — | — | Product string „HomePod“, PID **`0x12b0`** |

`B520AP` kommt im MobileDevice-Binary **nicht** als ASCII vor; Matching Host↔IPSW nutzt vor allem ProductType + BDID/CPID + BoardConfig aus dem Bundle.

---

## 4. USB-Gerätezustände, die der Host kennt

### 4.1 MobileDevice Mode-Typen (API-Ebene)

| Typ | Bedeutung |
|-----|-----------|
| `AMBootedModeDevice` / **BootedOS** | Normal laufendes OS (Lockdown/usbmux) |
| `AMRecoveryModeDevice` / **RecoveryMode** | Recovery |
| `AMDFUModeDevice` / **DFU** | klassisches DFU |
| `AMRestoreModeDevice` / **RestoreMode** | Restore-Phase (oft nach Recovery) |
| `AMPortDFUModeDevice` | Port-DFU (Mac/andere; Warnungen: BoardID/ChipID „should never be queried“) |
| `AMRTADModeDevice` / Ramrod | spezialisierte Pfade |

`AMRestorableDevice` kapselt diese Zustände; BootedOS-Restore verlangt u. a. `kAMRestorableDeviceStateBootedOS`.

### 4.2 USB-PIDs

| PID | Bedeutung (öffentlich / Trace) |
|-----|--------------------------------|
| **`0x12b0`** | HomePod **Normal** (TheAppleWiki; Trace + ioreg) |
| `0x1280`–`0x1283` | iOS Recovery (Wiki); AMP **startet Discovery** dafür |
| `0x1222`, `0x1227`, … | diverse historische Apple-DFU/WTF-PIDs; AMP pollt eine lange Liste |
| `0x12ac` | Apple TV Restore mode (Wiki) — **kein** HomePod-Eintrag |

Trace: Nach usbmuxd-Neustart registriert `AMPDeviceDiscoveryAgent` Discovery für viele DFU-PIDs (`0x1280`, `0x1281`, `0x1222`, …). Für <REDACTED_NAME> blieb die sichtbare Identität **`0x12b0` + BootedOS**.

### 4.3 Begriffe in Logs / Agenten

| Begriff | Verwendung |
|---------|------------|
| **BootedOS** | Normalzustand Restorable |
| **Recovery** / recovery mode | Zwischen-/Einstiegszustand Restore-SM |
| **DFU** | Preflight/Discovery; State-Machine-Wartezustände (`kRestoringWaitingForDFUToSecondDFURestore`, …) |
| **RestoreMode** | `AMRestoreModeDevice`, MobileRestore |
| **ATTACHED** / restorable discovered | Event beim Anstecken |
| **unsupported device class "AudioAccessory"** | nur Non-Restorable-AMDevice-Pfad |

---

## 5. DFU: nur benannt oder erreichbar beschrieben?

| Ebene | Befund |
|-------|--------|
| **IPSW** | DFU-Payloads existieren (`Firmware/dfu/iBSS|iBEC.b520…`); `SupportedProductTypeIDs.DFU` gesetzt |
| **Host-API** | Volle DFU-Typen + AuthInstall-Preflight; Restore-SM kennt DFU→Recovery→Restore |
| **Host-Discovery** | Lauscht auf **generische Apple-DFU-PIDs**, nicht speziell „HomePod-DFU-PID“ |
| **Öffentliche Doku** | Apple Support: USB an Mac / orangene LED / Finder-Wiederherstellen — **kein** DFU-Tastenrezept für HomePod |
| **TheAppleWiki** | `0x12b0` = HomePod; DFU-Seite **ohne** HomePod; kein HomePod-DFU-Abschnitt |
| **Lokale Praxis** | DFU-Hulk-Sweep: alle beobachteten Versuche blieben bei **`0x12b0`** |

**Bewertung:** DFU ist im **Firmware- und Host-Restore-Stack real vorgesehen** (Dateien + Codepfade). Ein **separater, öffentlich erreichbarer DFU-USB-Zustand für AudioAccessory5,1** ist in Metadaten/Doku **nicht als Bedienprozedur beschrieben** und wurde lokal **nicht beobachtet**. Ob der Host bei einem echten Finder-Restore das Gerät intern in DFU/Recovery schaltet, ist ohne Restore-Lauf nicht belegt — nur, dass die State-Machine darauf vorbereitet ist.

---

## 6. Ablauf: Erkennung → Auswahl → Vorbereitung (Soll-Pfad)

```
USB HomePod (PID 0x12b0)
  → usbmuxd
  → MobileDevice / AMPDeviceDiscoveryAgent
      ├─ AMDevice: class AudioAccessory → oft ignoriert (Sync)
      └─ AMRestorableDevice: ATTACHED BootedOS AudioAccessory5,1
  → UI (Finder / Apple Devices): Gerät anzeigen, Restore anbieten
  → Nutzer wählt IPSW ODER Apple lädt passendes signiertes IPSW
  → MobileDevice: Unzip → BuildManifest + Restore.plist
  → Match: ProductType AudioAccessory5,1
           + DeviceMap b520ap / CPID 0x8006 / BDID 0x22
           + Variant Erase | Upgrade | Recovery
  → Resolve SystemRestoreImage + TrustCache (+ Personalization)
  → [STOP dieser Analyse — kein PerformRestore]
```

Parallel (Support, nicht Firmware): `MobileDeviceUpdater` kann Host-DeviceSupport installieren (`board-id:0x22:chip-id:0x8006`) — das ist **kein** IPSW-Restore.

---

## 7. Trennung der Image-Arten

| Art | Beispiel | Rolle |
|-----|----------|-------|
| **Firmware-IPSW** | `AudioAccessory5,1_26.5_23L471_Restore.ipsw` | Offizielles OS-Restore/Update |
| **IPSW-intern DFU/Recovery-Komponenten** | `Firmware/dfu/iBSS.b520…`, Recovery-Identity | Stufen *innerhalb* des Firmware-Restores |
| **Developer Disk Image** | `tvOS_DDI` / kein `audioOS_DDI` | Debug — **nicht** dieser Restore-Pfad |
| **Host MobileDevice On Demand** | pkg `MobileDeviceOnDemand` | Mac-Tools |

---

## 8. Was bewusst nicht getan wurde

- Kein Restore-Klick / kein `AMRestorePerform*`
- Kein vollständiger IPSW-Download auf Disk (nur Manifest-Plists per Range)
- Keine Personalization/Tickets, kein Signieren
- Keine Lockdown-/EnterRecovery-Befehle an das Gerät

---

## 9. Referenzen

- Trace: `~/Desktop/homepod_trace_20260711_124904/live/unified_log_filtered.txt`
- `docs/homepod_dfu_hulk_sweep.md`, `docs/homepod_lockdown_inventory.md`
- [ipsw.me AudioAccessory5,1](https://ipsw.me/AudioAccessory5,1/), [ipswdl.com](https://ipswdl.com/info/AudioAccessory5,1)
- [TheAppleWiki USB Product IDs](https://theapplewiki.com/wiki/USB_Product_IDs) (`0x12b0` HomePod)
- Apple Support (Kontext Finder/USB): z. B. HT108389 / verwandte HomePod-Reset-Artikel
