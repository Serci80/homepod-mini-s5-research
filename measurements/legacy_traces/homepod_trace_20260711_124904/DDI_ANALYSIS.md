# DDI-Analyse — HomePod Trace (nur Lesen)

**Quelle:** `/Users/<USER>/Desktop/homepod_trace_20260711_124904`  
**Fenster:** before `2026-07-11T12:49:07Z` → after `2026-07-11T12:52:58Z` (lokal ~14:49–14:52)  
**Gerät:** UDID `<REDACTED_DEVICE_ID>`, CoreDevice-UUID `<UUID>`, Modell `AudioAccessory5,1` („<REDACTED_NAME>“)  
**Methode:** nur Lesen — keine Mounts, keine Gerätebefehle, keine Dateiänderungen außer dieser Auswertung.

---

## Kurzfazit

Xcode fordert dreimal einen **personalized tvOS_DDI**-Mount an. MobileDevice lehnt jeweils **auf dem Mac** ab, bevor ein Image-Transfer zum HomePod stattfindet: `0xe800010f` = `kAMDMobileImageMounterPersonalizedBundleMissingVariantError`. Ursache: Host wählt `tvOS_DDI` (wegen `SDKPlatform=appletvos` für AudioAccessory), aber die Bundle-Varianten decken nur Apple-TV-Produkttypen ab — nicht `AudioAccessory5,1`. Es gibt **kein** `audioOS_DDI` unter `/Library/Developer/DeveloperDiskImages/`.

---

## 1. Trefferübersicht (filtered log)

| Muster | Treffer (filtered) | Bemerkung |
|--------|-------------------|-----------|
| `tvOS_DDI` | 6 | 3× Ask + 3× Fail |
| `12040` | 3 | CoreDeviceError outer |
| `0xe800010f` | 3 | MobileDevice underlying |
| `PersonalizedBundleMissingVariant` | 3 | Fehlername |
| `DeveloperDiskImage` / `ImageMounter` / `MobileImageMounter` | 6 / 3 / 3 | in Fail-Text |
| `PersonalizedImage` | 0 | Klasse nur im Framework-Binary |
| `MobileDeviceUpdater` | 286 | Host-Update-UI (separat vom DDI-Mount) |
| `MobileDevice.framework` | 38 | Pfade / usbmuxd-Reload |
| `AMDevice` | 8 | nach usbmuxd-Neustart |
| `HomePod` | 2 | USB-Produktname in Polls/Snapshots |
| `0x12b0` | 1 | AMP nach Reconnect |
| `audioOS` | 0 | weder Log noch DDI-Ordner |

Primärdatei: `live/unified_log_filtered.txt` / `live/unified_log_raw.txt`.

---

## 2. Drei Mount-Versuche — Sequenzen

Alle drei Folgen sind strukturell identisch (~37 ms Ask→Fail).

### Versuch 1 — 14:49:31.590 … 14:49:31.762

| Zeit | Prozess | Subsystem/Kategorie | Inhalt |
|------|---------|---------------------|--------|
| 14:49:31.590 | **Xcode** `[504]` | `com.apple.dt.coredevice:action` | `AcquireDeviceUsageAssertionAction` auf `BE5777EF-…` |
| 14:49:31.592 | CoreDeviceService `[859]` | `useassertion` / `ScreenViewingURLHelper` | Tunnel/Power-Assertion; OS als `26.5` / `23L471 **(tvOS)**` |
| 14:49:31.621–624 | **MDRemoteServiceSupport** `[3294]` | `RemoteServiceDiscovery` | `com.apple.remoted`-Browsing (Host-XPC-Helfer) |
| 14:49:31.624 | CoreDeviceService | `action` | `EnableDeveloperDiskImageServicesAction` |
| 14:49:31.626 | CoreDeviceService | `developerdiskimage` | **Best DDI** `platform='tvOS'` → `/Library/Developer/DeveloperDiskImages/tvOS_DDI`, build `17B100`, variant Public/external |
| 14:49:31.626 | CoreDeviceService | `enabledeveloperdiskimageserviceaction` | „Getting DDI metadata from the device“; Tunnel über `utun5`/HTTP2 |
| 14:49:31.700 | CoreDeviceService | `com.apple.mobiledevice:All` | Power-Assertion-Service auf Gerät: `0xe8000084` (fehlgeschlagen) |
| 14:49:31.701 | CoreDeviceService | `enabledeveloperdiskimageserviceaction` | `mountPersonalizedBundle(…)`: transfer `tvOS_DDI` → Gerät; Options `MountedBundlePath=file:///…/tvOS_DDI/`, `UseCredentials=false` |
| 14:49:31.738 | CoreDeviceService | `enabledeveloperdiskimageserviceaction` | **Mount failed** `CoreDeviceError 12040` / underlying `0xe800010f` |
| 14:49:31.748 | Xcode `[504]` | `useassertion` | Failed to acquire usage assertion |
| 14:49:31.762 | Xcode `[504]` | `DVTDeviceOperation` | UDID `00008006-…`: „developer disk image could not be mounted“ → Retry-Queue |

**Fehlerkette (vollständig, Truncation wie im Log):**

```
CoreDeviceError(errorCode: 12040,
  NSLocalizedDescription: "The developer disk image could not be mounted on this device.",
  DDIPath: "/Library/Developer/DeveloperDiskImages/tvOS_DDI",
  NSURL: file:///Library/Developer/DeveloperDiskImages/tvOS_DDI/,
  NSUnderlyingError Domain=com.apple.mobiledevice Code=-402652913
    "Error mounting image: 0xe800010f
     (kAMDMobileImageMounterPersonalizedBundleMissingVariantError:
      The bundle image is missing the requested variant for this device.)"
    NSUnderlyingError …
      "Failed to initialize image properties: 0xe800010f
       (kAMDMobileImageMounterPersonalizedBundleMissingVariantError: …)")
```

### Versuch 2 — 14:50:06.959 … 14:50:07.110

Gleiche Kette; zusätzliche Fehler-UserInfo: `DDIBuildUpdate: 17B100 (developerTools)`, `DeviceFusing: "prod"`.

### Versuch 3 — 14:50:42.409 … 14:50:42.513

Wieder gleiche Kette (parallel zu MobileDeviceUpdater-UI / PlugInKit-Holds auf Xcode.app).

### ±30 s Kontext — was sonst im Fenster liegt

**Versuch 1 (±30 s, 14:49:01–14:50:02):**

- Vorher: Xcode DNS/Resolve (~14:49:27), dann Usage-Assertion.
- Parallel: Bluetooth-`NearbyAudioAccessory`-Noise (irrelevant für Mount).
- Nachher: Xcode queued preparation wegen Mount-Fehler; kein erfolgreicher zweiter Mount bis Versuch 2.

**Versuch 2 (±30 s, 14:49:37–14:50:37):**

- 14:50:15–25: **MobileDeviceUpdater** `[3285]` frontmost → `softwareupdated` Client → Auth `system.install.apple-software*` → Predicate  
  `ANY tags CONTAINS[c] "DEVICESUPPORT" AND "board-id:0x22:chip-id:0x8006" IN tags`  
  → Product `089-04537` (Host DeviceSupport/MobileDevice On Demand — **nicht** DDI-Mount).
- DDI-Fail bei 14:50:07 ist **unabhängig** vom späteren Install-Klick (~14:50:17).

**Versuch 3 (±30 s, 14:50:12–14:51:13):**

- Fortsetzung Host-Paketinstall; ~14:51:04 **usbmuxd**-Neustart aus neuem Framework-Pfad.
- 14:51:10 AMP: `product ID = 0x12b0`, class `AudioAccessory` (ignoriert für Music/AMP-Restore-UI).

---

## 3. Beantwortung der Kernfragen

### Welcher Prozess fordert den Mount an?

1. **Xcode** PID **504** — `AcquireDeviceUsageAssertionAction` (Reason im Assertion-State: *„DDI + Extended Info due to transportTypeAllowsPersistence“*).
2. **CoreDeviceService** PID **859** — führt `EnableDeveloperDiskImageServicesAction` aus und ruft MobileDevice `mountPersonalizedBundle` auf.
3. MobileDevice-API läuft **im Prozess CoreDeviceService** (`com.apple.mobiledevice:All`-Logs dort).

Nicht: MobileDeviceUpdater (der macht nur Host-Softwareupdate).

### Welcher Service auf dem HomePod antwortet?

| Beleg | Bedeutung |
|-------|-----------|
| „Getting DDI metadata from the device“ + `utun5` HTTP2-Tunnel | CoreDevice-Remote-Kanal zum Gerät war kurz offen |
| Power-Assertion: `Could not receive message from power assertion service on device … 0xe8000084` | Ein Geräte-Service für Power-Assertion antwortete nicht erfolgreich |
| **Kein** Log von `com.apple.mobile.mobile_image_mounter` / „Preparing to mount … on …“ | Der eigentliche Image-Mounter-Mount auf dem Gerät wurde in diesem Trace **nicht** erreicht |
| MDRemoteServiceSupport | Host-seitiger Remoted-Helper, nicht der Geräte-Mounter |

**Fazit:** Das Gerät ist über CoreDevice erreichbar (Metadaten/Tunnel), aber die Ablehnung `0xe800010f` entsteht **vor** einem erfolgreichen `mobile_image_mounter`-Mount. Welcher konkrete Lockdown-Service die DDI-Metadaten lieferte, ist in den Logs `<private>` / nicht namentlich ausgewiesen.

### Welcher Image-Typ?

- Typ: **Personalized Developer Disk Image Bundle** (`mountPersonalizedBundle` / Klasse `PersonalizedImage` im Framework)
- Host-Auswahl: **platform `tvOS`**, variant Public/external, build **17B100**
- Bundle-Inhalt laut `BuildManifest.plist`: nur **AppleTV**-Produkttypen + `iSim1,1`; Variants `Customer tvOS Developer PDI` / `Cryptex Developer Disk Image`
- DeviceFusing (Versuch 2): **`prod`**

### Welcher DDI-Pfad?

```
/Library/Developer/DeveloperDiskImages/tvOS_DDI
```

Options: `MountedBundlePath = file:///Library/Developer/DeveloperDiskImages/tvOS_DDI/`, `UseCredentials = false`.

Vorhandene DDI-Roots auf dem Mac: `iOS_DDI`, `tvOS_DDI`, `watchOS_DDI`, `xrOS_DDI` — **kein `audioOS_DDI`**.

### Ablehnung: Mac oder Gerät?

**Mac (Host), lokal in MobileDevice.**

Begründung:

1. Innere Meldung: **„Failed to initialize image properties“** → Methode `-[PersonalizedImage initializeImageProperties:]` (String im Binary).
2. Dauer Ask→Fail ≈ **37 ms** — zu kurz für Image-Transfer/Personalization-Roundtrip.
3. Keine Trace-Zeile „Preparing to mount … (deviceClass: …)“ für diese Versuche.
4. Fehlertext: Bundle **fehlt die angeforderte Variante für dieses Gerät** — Manifest-Lookup auf Host-Seite gegen Geräteattribute.
5. `tvOS_DDI` SupportedProductTypes enthalten **kein** `AudioAccessory*`.

### Entspricht `0xe800010f` einer bekannten Konstante?

**Ja.**

| Darstellung | Wert |
|-------------|------|
| Hex | `0xe800010f` |
| Signed (NSError Code) | `-402652913` |
| Symbol | `kAMDMobileImageMounterPersonalizedBundleMissingVariantError` |
| Localizable (en) | „The bundle image is missing the requested variant for this device.“ |

Bestätigt in:

- Trace-Fehlertext
- `/Library/Apple/.../MobileDevice` (Symbol-String)
- `Resources/en.lproj/Localizable.strings`

Verwandte Konstanten im gleichen Binary (Auszug):  
`…PersonalizedBundleManifestError`, `…PersonalizedBundleHostMountError`, `…PersonalizedVariantAlreadyMountedError`, plus klassische `kAMDMobileImageMounterImageMountFailed` usw.

---

## 4. Statische Untersuchung MobileDevice.framework

Pfad: `/Library/Apple/System/Library/PrivateFrameworks/MobileDevice.framework`  
Version: **1827.100.17.100.1** (Info.plist / version.plist)  
mtime nach On-Demand-Install: **2026-07-11 14:50**

### Relevante Strings / APIs

- Klasse **`PersonalizedImage`** mit `initializeImageProperties:`, `initializeDeviceAttributes:`, `mountImage:`, `mountRemoteImage:…`
- Format: `Failed to initialize image properties: 0x%08x (%s: %@)`
- Alle `kAMDMobileImageMounter*` inkl. **MissingVariant**

### Produktklassen / HomePod

Eingebettete Geräte-Tabelle (XML-Plist im Binary):

| ProductType | BoardID | ChipID | SDKPlatform |
|-------------|---------|--------|-------------|
| **AudioAccessory5,1** | **0x22** | **0x8006** | **appletvos** |
| AudioAccessory1,1 | 0x38 | 0x7000 | appletvos |
| AudioAccessory1,2 | 0x1a | 0x7000 | appletvos |
| AudioAccessory6,1 / 99,x | (Strings vorhanden) | | |

Das erklärt:

- CoreDevice meldet Build als **`(tvOS)`** und wählt **`tvOS_DDI`**
- MobileDeviceUpdater-Predicate: `board-id:0x22:chip-id:0x8006` (exakt <REDACTED_NAME>)

Weitere Strings: `AudioAccessory`, `Device class does not support lockdown: '%@'.`  
Kein String `audioOS_DDI` / `HomePod` als ProductType (nur AudioAccessory-Familie).

### PID `0x12b0`

- **Nicht** als ASCII `0x12b0` / `12b0` im Framework-Binary.
- Im Trace eindeutig:  
  `AMPDeviceDiscoveryAgent … product ID = 0x12b0` für UDID `<REDACTED_DEVICE_ID>`, danach `unsupported device class "AudioAccessory"`.
- USB (ioreg, stabil vor/nach): `idVendor=1452` (`0x05AC`), `idProduct=4784` (`0x12b0`), Product „HomePod“.

### Plists

Unter dem Framework: Info/version, MobileDeviceUpdater, ClientDescription*, XPC-Infos.  
**Keine** Plist mit HomePod/`0x12b0`/DDI-Varianten — die Gerätezuordnung steckt im Binary (eingebettete Tabelle).

---

## 5. Trennung: DDI-Fail vs. „Installieren“-Dialog

| Ereignis | Zeit | Bedeutung |
|----------|------|-----------|
| DDI-Fails | 14:49:31, 14:50:07, 14:50:42 | Xcode/CoreDevice ↔ tvOS_DDI |
| MobileDeviceUpdater Install | ~14:50:15–14:51:09 | Host-Pakete `MobileDeviceOnDemand` + `CoreTypes` |
| Framework-Reload / usbmuxd | ~14:51:04 | neues Binary unter `/Library/Apple/...` |

Der Klick auf „Installieren“ hat den DDI-Fehler **nicht** behoben und betraf **nicht** die HomePod-Firmware.

---

## 6. Kausalkette (kompakt)

```
Xcode[504]
  └─ AcquireDeviceUsageAssertion (needs DDI)
       └─ CoreDeviceService[859]
            ├─ klassifiziert Gerät als tvOS (SDKPlatform appletvos / AudioAccessory5,1)
            ├─ wählt /Library/Developer/DeveloperDiskImages/tvOS_DDI (17B100)
            ├─ holt kurz DDI-Metadaten über CoreDevice-Tunnel (utun5)
            └─ MobileDevice PersonalizedImage.initializeImageProperties
                 └─ Bundle hat keine Variante für AudioAccessory5,1
                      └─ 0xe800010f / kAMD…MissingVariantError
                           └─ CoreDeviceError 12040
```

---

## 7. Quellen

- `live/unified_log_raw.txt` / `unified_log_filtered.txt`
- `after/ioreg_iousb*.txt`, `live/ioreg_usb_poll.txt`
- `/Library/Developer/DeveloperDiskImages/tvOS_DDI/{version.plist,Restore/BuildManifest.plist}`
- `/Library/Apple/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/{MobileDevice,Resources/...}`

**Nicht geändert / nicht ausgeführt:** keine Mounts, keine Lockdown-Starts, keine Gerätekommandos.
