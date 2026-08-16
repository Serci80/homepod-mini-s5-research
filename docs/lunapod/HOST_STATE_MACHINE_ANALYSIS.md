# Host-Zustandsmaschine — AudioAccessory5,1 (nur Lesen)

**Ziel:** Rekonstruktion der macOS-Restore-Zustandsmaschine für HomePod mini, ohne Gerätebefehle und ohne Restore-Start.  
**Quellen:** MobileDevice 1827.100.17.100.1, AMPDevices Support-Agents, CoreDevice, LaunchAgents/Daemons, Trace `homepod_trace_20260711_124904`.  
**Hinweis:** „AppleMobileDeviceSupport“ erscheint hier als **MobileDevice.framework** / Paket `MobileDeviceOnDemand` (kein separates Support-Bundle-Produkt gefunden).

Vertrauensstufen: **`[OK]`** bestätigt · **`[~]`** wahrscheinlich · **`[?]`** offen  
Rollen: **E** = Erkennung · **A** = Auswahl/Zuordnung · **Ü** = echter Zustandsübergang (API/SM vorhanden; Ausführung im Trace nicht beobachtet, außer wo vermerkt)

---

## 1. Architektur (Host)

```
USB (IOKit)
  └─ usbmuxd  (/Library/Apple/.../usbmuxd)
       └─ MobileDevice.framework
            ├─ AMDevice / AMRestorableDevice  (Zustände, Mode-Proxies)
            ├─ AMRestorePerform*              (DFU / Recovery / RestoreMode)
            └─ AuthInstall (iBSS/iBEC, ApInRomDFU, Nonces)
                 │
                 ├─ AMPDeviceDiscoveryAgent   (Restorable-Events, DFU-PID-Discovery)
                 ├─ AMPDevicesAgent           (MobileRestore-State-Machine, UI-Pfad)
                 ├─ MobileDeviceUpdater       (BootedOS → Framework-Update, kein IPSW)
                 └─ CoreDevice                (optional MobileRestore-Representations;
                                              Xcode/DDI separat, siehe DDI_ANALYSIS)
```

Launchd:

| Label | Binary | Rolle |
|-------|--------|-------|
| `com.apple.usbmuxd` | `…/MobileDevice…/usbmuxd` | USB-Mux |
| `com.apple.AMPDeviceDiscoveryAgent` | `AMPDeviceDiscoveryAgent` | Geräte-/Restorable-Discovery |
| `com.apple.AMPDevicesAgent` | `AMPDevicesAgent` | Restore/Update-SM |
| `com.apple.deviceinterfaced` | deviceinterfaced | DFU-Transport-XPC (IOKit-Match u. a. PID `0x1881`, nicht HomePod-Normal) |

---

## 2. Fundkatalog (Auswahl)

### 2.1 MobileDevice.framework

| # | Pfad | Symbol / String | Kontext | Zustand | Rolle | Stufe |
|---|------|-----------------|---------|---------|-------|-------|
| 1 | `…/MobileDevice` | `AudioAccessory5,1` (+ BoardID `0x22`, ChipID `0x8006`, SDK `appletvos`) | Geräte-Tabelle im Binary | Produktklasse | **A** | **[OK]** |
| 2 | derselbe | `AMRestorableDevice`, `AMRestorableDeviceGetState` | Restorable-Kapselung | alle Restorable-Zustände | **E** | **[OK]** |
| 3 | derselbe | `AMRestorableDeviceCopyDFUModeDevice` / `…Recovery…` / `…RestoreMode…` | Mode-Proxy aus Restorable | DFU / Recovery / RestoreMode | **E** | **[OK]** |
| 4 | derselbe | `AMBootedModeDevice`, „BootedOS mode device connected“ | Normalbetrieb | **BootedOS** | **E** | **[OK]** |
| 5 | derselbe | `AMDFUModeDevice`, `AMDFUModeDeviceGetProductID`, „DFU mode device connected“ | DFU-Proxy inkl. ProductID | **DFU** | **E** | **[OK]** |
| 6 | derselbe | `AMRecoveryModeDevice`, `AMRecoveryModeDeviceReboot`, „Recovery mode device connected“ | Recovery-Proxy | **Recovery** | **E**/**Ü** | **[OK]** API, Ausführung **[?]** |
| 7 | derselbe | `AMRestoreModeDevice`, `AMRestorePerformRestoreModeRestore*` | Restore-Phase | **RestoreMode** | **Ü** | **[OK]** API, nicht im Trace |
| 8 | derselbe | `AMRestorableDevicePutIntoDFU` | erzwingt DFU | BootedOS→DFU | **Ü** | **[OK]** Symbol; Trace: nicht gesehen |
| 9 | derselbe | `AMRestorableDeviceRebootToRecovery` | Reboot in Recovery | →Recovery | **Ü** | **[OK]** Symbol; Trace: nicht gesehen |
| 10 | derselbe | `AMDeviceEnterRecovery` | klassischer Enter-Recovery | →Recovery | **Ü** | **[OK]** Symbol; Trace: nicht gesehen |
| 11 | derselbe | `AMRestorePerformDFURestore` / `…RecoveryModeRestore` / `…RestoreModeRestore` | eigentliche Restore-Stufen | DFU/Recovery/RestoreMode | **Ü** | **[OK]** Symbole; **nicht** ausgeführt |
| 12 | derselbe | `AMDFUModeDeviceCopyAPNonce` / `CopySEPNonce` (auch Recovery) | Nonce-APIs am Mode-Device | DFU/Recovery | **A** (Personalization) | **[OK]** |
| 13 | derselbe | `ApInRomDFU`, `_kAMAuthInstallApParameterInRomDFU` | AuthInstall-Parameter | DFU-Kontext | **A** | **[OK]** |
| 14 | derselbe | `iBSS` / `iBEC` / `ApiBSSKey` / `ApiBECKey` | Build-Identity-Keys | DFU-Bootloader-Auswahl | **A** | **[OK]** |
| 15 | derselbe | `AMBootedOSResolveSystemRestoreImageOptions` | Image-Auswahl bei BootedOS | BootedOS | **A** | **[OK]** |
| 16 | derselbe | „Can't get AMDeviceRef … not in state `kAMRestorableDeviceStateBootedOS`“ | State-Enum-Name | BootedOS | **E** | **[OK]** |
| 17 | derselbe | `AMRestorableDeviceGetProductID`, `location ID = 0x%x, product ID = 0x%x` | USB Product ID lesen | alle Modes | **E** | **[OK]** |
| 18 | derselbe | `b520` nur indirekt (`hasInternalB520Children`) | kein volles `b520ap`-ASCII | Board | **[~]** | |
| 19 | derselbe | Literal `0x12b0` / `0x22008006` | **nicht** als ASCII gefunden | USB/ProductTypeID | **[?]** in Binary; Werte aus Trace/IPSW | |

### 2.2 AMPDeviceDiscoveryAgent

| # | Pfad | Symbol / String | Kontext | Zustand | Rolle | Stufe |
|---|------|-----------------|---------|---------|-------|-------|
| 20 | `…/AMPDeviceDiscoveryAgent` | `_AMPDeviceClassAudioAccessory` | Geräteklasse | AudioAccessory | **E** | **[OK]** |
| 21 | derselbe | `handleRestorableDeviceEvent:` | Restorable attach/detach | BootedOS/… | **E** | **[OK]** |
| 22 | Trace | `ATTACHED BootedOS AudioAccessory` + `productType = AudioAccessory5,1` + `product ID = 0x12b0` | Live-Erkennung <REDACTED_NAME> | **BootedOS** | **E** | **[OK]** |
| 23 | Trace | `ignoring kAMDeviceAttached … unsupported device class "AudioAccessory"` | Sync-Pfad ignoriert Klasse | BootedOS | **E** (Filter) | **[OK]** |
| 24 | derselbe / Trace | `Starting Device Discovery for DFU devices with VID 0x5ac PID 0x12xx…` | Lauscht generische DFU-PIDs | **DFU** (erwartet) | **E** | **[OK]** Discovery; HomePod-PID **[?]** |
| 25 | derselbe | `switching to recovery mode for device` | Log-Text Übergang | →Recovery | **Ü** | **[~]** Text; Trace ohne Event |
| 26 | derselbe | `AMRestoreEnableExtraDFUDevices` | Extra-DFU-Registrierung | DFU | **A** | **[OK]** |

### 2.3 AMPDevicesAgent (MobileRestore-SM)

| # | Pfad | Symbol / String | Kontext | Zustand | Rolle | Stufe |
|---|------|-----------------|---------|---------|-------|-------|
| 27 | `…/AMPDevicesAgent` | `AMPDevicesAgent: Using MobileRestore state machine` | SM-Wahl | Restore-Fluss | **A** | **[OK]** |
| 28 | derselbe | `kRestoringWaitingForDFUToSecondDFURestore` | Wartezustand | DFU→DFU | **Ü** (SM) | **[OK]** Name |
| 29 | derselbe | `kRestoringWaitingForSecondDFUToRecoveryModeRestore` | | DFU→Recovery | **Ü** | **[OK]** |
| 30 | derselbe | `kRestoringWaitingForRecoveryToSecondRecoveryModeRestore` | | Recovery→Recovery | **Ü** | **[OK]** |
| 31 | derselbe | `kRestoringWaitingForSecondRecoveryToRestoreModeRestore` | | Recovery→RestoreMode | **Ü** | **[OK]** |
| 32 | derselbe | `kRestoringWaitingForRestoreModeRestore` / `…Appearance` | | RestoreMode | **Ü** | **[OK]** |
| 33 | derselbe | `kRestoringWaitingForPostRebootDFUOrRecoveryModeAppearance` | nach Reboot | DFU oder Recovery | **Ü** | **[OK]** |
| 34 | derselbe | `kRestoringWaitingForMobileRestoreRestore` / `…CommitStashBag` | MobileRestore-Pfad | Restore | **Ü** | **[OK]** |
| 35 | derselbe | `AMPDevicesAgent: Entering recovery mode` + `AMRecoveryModeDeviceSetAutoBoot` / `Reboot` | aktiver Übergang | →Recovery | **Ü** | **[OK]** Codepfad; Trace: nicht |
| 36 | derselbe | `AMDeviceEnterRecovery failed` | Fehlerpfad EnterRecovery | →Recovery | **Ü** | **[OK]** |
| 37 | derselbe | `mobileDeviceDFUProductTypeID` / `mobileDeviceRecoveryProductTypeID` | genau einer ≠ 0 | DFU **oder** Recovery Matching | **A** | **[OK]** |
| 38 | derselbe | `AudioAccessory`, `BootedOS`, `mRestorableBootedOSDevicesArray` | Klasse in Agent | BootedOS | **E** | **[OK]** |
| 39 | derselbe | `AMRestorableDeviceCopyRestoreModeDevice` | Proxy holen | RestoreMode | **E** | **[OK]** |

Rekonstruiertes SM-Gerüst (aus State-Namen, **[~]** Reihenfolge typisch Apple):

```
[Queue/Download/Controller]
        │
        ▼
kRestoring…
  → wait DFU (ggf. 2×)
  → wait Recovery (ggf. 2×)
  → wait RestoreMode appearance
  → RestoreMode restore / MobileRestore restore
  → CommitStashBag
  → PreparingForReboot
  → wait post-reboot DFU|Recovery appearance
  → wait post-restore appearance
```

### 2.4 MobileDeviceUpdater

| # | Pfad | Fund | Zustand | Rolle | Stufe |
|---|------|------|---------|-------|-------|
| 40 | `…/MobileDeviceUpdater` | Imports `AMRestorableDeviceGetState`, `NeedsUpdatedFramework`, … | BootedOS | **E**/**A** Host-Support | **[OK]** |
| 41 | Trace | `BootedOS mode device connected` | BootedOS | **E** | **[OK]** |
| 42 | Trace | Predicate `board-id:0x22:chip-id:0x8006` | DeviceSupport-Tags | **A** | **[OK]** (Host-Update, kein IPSW) |

### 2.5 CoreDevice.framework

| # | Pfad | Fund | Zustand | Rolle | Stufe |
|---|------|------|---------|-------|-------|
| 43 | `…/CoreDevice` | `enableMobileRestoreDeviceRepresentations` | MobileRestore-Bridge | **A** | **[~]** |
| 44 | derselbe | Import `_AMRestorableDevicePutIntoDFU` | →DFU | **Ü** | **[OK]** Symbol-Link |
| 45 | derselbe | `RestorableDeviceState`, `bootedOS` | State-Spiegel | BootedOS | **E** | **[OK]** |
| 46 | derselbe | `AudioAccessory1,2` / `99,1` (nicht 5,1 als Fokus) | Produktstrings | — | **[~]** |

### 2.6 IPSW-Metadaten (Host-Auswahl, nicht Host-Binary)

| # | Quelle | Fund | Rolle | Stufe |
|---|--------|------|-------|-------|
| 47 | `Restore.plist` | `SupportedProductTypeIDs.DFU/Recovery = 0x22008006` | **A** Matching-ID | **[OK]** |
| 48 | `BuildManifest` | `RecoveryVariant`, `ApInRomDFU` Rules, iBSS/iBEC Paths | **A** Komponenten | **[OK]** |
| 49 | `BuildManifest` | Identity Erase/Upgrade/Recovery | **A** | **[OK]** |

### 2.7 Was im Trace **nicht** vorkommt (Grenze)

Keine Logzeilen zu: `AMDeviceEnterRecovery`, `PutIntoDFU`, `RebootToRecovery`, `AMRestorePerform*`, `Entering recovery mode`, PID-Wechsel weg von `0x12b0`.  
→ Übergangs-APIs sind **statisch belegt**, für <REDACTED_NAME> im Beobachtungsfenster **nicht aktiviert** **[OK]** Negativbefund.

---

## 3. Zustandsmaschine (Rekonstruktion)

```
                 Erkennung [OK]                    Auswahl [OK]              Übergang [?]
                 ──────────────                    ────────────              ─────────────
 USB 0x12b0 ──► AMRestorable / BootedOS ──► ProductType AudioAccessory5,1
                deviceClass AudioAccessory       Board 0x22 / Chip 0x8006
                (Sync-AMDevice: ignore)          IPSW Variant Erase|Update|
                                                  RecoveryVariant

        ┌── PutIntoDFU / PerformDFURestore ──► DFU ──► iBSS/iBEC (+ ApInRomDFU)
        │      [OK] API  [?] HomePod-USB-PID
        │
 BootedOS ──┬── RebootToRecovery / EnterRecovery ──► Recovery ──► Recovery-OS / Rules
        │      [OK] API  [?] USB-PID
        │
        └── BootedOSResolveSystemRestoreImage ──► (?) direkter MobileRestore
               [OK] Symbol  [?] ob Finder das für HomePod nutzt

 DFU ──(SM wait)──► Recovery ──(SM wait)──► RestoreMode ──► Ramdisk + OS .aea
      [OK] State-Namen in AMPDevicesAgent              [OK] Manifest-Komponenten
      [?] tatsächliche HomePod-Sequenz
```

---

## 4. Abschlusstabelle

| Zustand | Host-Name | erwartete USB-Kennung | ausgewählte Komponenten | belegte Übergänge |
|---------|-----------|----------------------|-------------------------|-------------------|
| **Normal / BootedOS** | `BootedOS`, `AMBootedModeDevice`, `kAMRestorableDeviceStateBootedOS` | **`0x12b0`** **[OK]** Trace/Wiki | Lockdown/usbmux; ProductType `AudioAccessory5,1`; Restorable attach | Erkennung **[OK]**; →DFU/`Recovery` nur als API **[OK]** / Lauf **[?]** |
| **DFU** | `AMDFUModeDevice`, „DFU mode device“, SM `kRestoringWaitingFor*DFU*` | **[?]** HomePod-PID; Host pollt `0x122x`/`0x128x` **[OK]**; Match-ID **`0x22008006`** **[OK]** IPSW | `iBSS`/`iBEC` (`Firmware/dfu/…b520…`); `ApInRomDFU`; APNonce/SEPNonce-APIs | Discovery **[OK]**; `PutIntoDFU` / `AMRestorePerformDFURestore` **[OK]** Symbole; beobachtet **[?]** |
| **Recovery** | `AMRecoveryModeDevice`, „recovery mode“, SM `*RecoveryMode*` | **[?]** (iOS-PIDs `0x1280`–`0x1283` nur generisch) | Recovery-Identity / `RecoveryVariant`; ggf. Recovery-OS AEA; `AMRecoveryModeDeviceReboot` | `RebootToRecovery` / `EnterRecovery` / Agent „Entering recovery mode“ **[OK]** Code; Trace **[?]** |
| **RestoreMode** | `AMRestoreModeDevice`, SM `*RestoreModeRestore*` | **[?]** | `RestoreRamDisk` `.dmg`; personalisierte Images; `AMRestorePerformRestoreModeRestore*` | SM-Wartezustände **[OK]** Namen; Ausführung **[?]** |
| **Post-Restore / Reboot** | `kRestoringPreparingForReboot`, `*PostRebootDFUOrRecovery*`, „Waiting for post-restore appearance“ | wieder BootedOS **`[~]`** `0x12b0` | — | nur SM-Strings **[OK]**; nicht beobachtet **[?]** |
| **Host-Support (kein Geräte-Restore)** | MobileDeviceUpdater + BootedOS | `0x12b0` | MobileDeviceOnDemand / `board-id:0x22:chip-id:0x8006` | Trace **[OK]** Install-Pfad |

---

## 5. Bezug zu T1–T7 / K1–K12 (`IPSW_ANALYSIS` §1b)

| Lücke | Host-Befund |
|-------|-------------|
| T1 BootedOS→DFU | API `PutIntoDFU` + PerformDFU **[OK]**; HomePod-USB **[?]** |
| T2 BootedOS→Recovery | `RebootToRecovery` / `EnterRecovery` **[OK]**; Beobachtung **[?]** |
| T3–T4 DFU→…→RestoreMode | AMPDevicesAgent-State-Namen **[OK]**; HomePod-Lauf **[?]** |
| T5 direkter BootedOS-Restore | `AMBootedOSResolveSystemRestoreImageOptions` **[OK]**; Nutzung **[?]** |
| K2/K3 USB DFU/Recovery | nur generische Discovery-PIDs **[OK]**; keine AudioAccessory-PID-Zuordnung **[?]** |
| K5 `0x22008006` | in IPSW **[OK]**; Host matcht über `*ProductTypeID` Felder **[~]** |
| K6/K7 Nonces | `CopyAPNonce`/`CopySEPNonce` an DFU/Recovery-Devices **[OK]** |

---

## 6. Grenzen dieser Analyse

- Keine Restore-/Recovery-Kommandos gesendet, keine SM durchlaufen.  
- Keine Images gemountet.  
- State-Enum-Zahlenwerte (`kRestoring…`) nur als **String-Namen** rekonstruiert.  
- `0x12b0` / `0x22008006` nicht als ASCII in MobileDevice; Belege aus Trace bzw. IPSW.

---

## 7. Artefakte

| Pfad | Inhalt |
|------|--------|
| `exports/host_state_machine/strings_*.txt` | String-Extrakte |
| `exports/host_state_machine/md_*.txt` | MobileDevice-Kategorien |
| `exports/host_state_machine/nm_mobiledevice_restorable.txt` | exportierte Symbole |
| `docs/IPSW_ANALYSIS.md` §1b | fehlende Übergänge/Kennungen |
| `docs/RESTORE_PATH_ANALYSIS.md` | IPSW-Erkennungspfad |
