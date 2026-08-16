# Restore-Orchestrator — Entscheidungslogik für AudioAccessory5,1

**Ziel:** Statische Rekonstruktion, wie **AMPDevicesAgent**, **AMPDeviceDiscoveryAgent** und **MobileDevice.framework** zwischen **BootedOS**, **DFU**, **Recovery** und **RestoreMode** entscheiden — speziell für HomePod mini (`AudioAccessory5,1`).  
**Methode:** nur Lesen (strings/nm, IPSW-Metadaten, Trace `homepod_trace_20260711_124904`). Keine API-Aufrufe, kein Restore-Start.  
**Artefakte:** `exports/restore_orchestrator/`, `exports/host_state_machine/`, `docs/HOST_TRANSITION_API_ANALYSIS.md`.

Vertrauensstufen: **`[OK]`** · **`[~]`** · **`[?]`**  
Aktionstyp: **A** = Host fordert Übergang aktiv · **W** = Host wartet auf Re-Enumeration · **I** = Host wählt nur IPSW-Identity/Metadaten

---

## 1. Kurzfazit

| Frage | Antwort für AudioAccessory5,1 |
|-------|-------------------------------|
| Welcher Orchestrator? | Finder/Apple Devices → **AMPDevicesAgent** → `AMRestorableDeviceRestore` → MobileDevice **`_AMRestorableStateMachine`** + **`AMRestorePerform*`** |
| Welche SM? | Bei Mobile-Geräten: **`AMPDevicesAgent: Using MobileRestore state machine`** (nicht iTunes/iPod-SM) |
| AudioAccessory in der Kette? | **Ja** in Restorable-Pfad; **Sync-AMDevice** wird ignoriert |
| BootedOS→DFU/Recovery im Trace? | **Nein** — Trace war Host-Support-Install, kein Firmware-Restore |
| PutIntoDFU im Finder-Pfad? | **Nein** — AMPDevicesAgent importiert `PutIntoDFU` nicht; wartet auf DFU-Appearance |
| Identity-Auswahl | **`AuthInstallRestoreBehavior`** / **`RestoreBehavior`** steuert Erase vs Upgrade; **`RecoveryVariant`** verknüpft Recovery-OS-Identity |
| Literale `RequiresDFU`/`SupportsDFU`? | **Nicht gefunden** in Host-Binaries — Entscheidung über SM + StartingState + ProductTypeIDs |

---

## 2. Schichtenmodell

```
Finder / Apple Devices
        │
        ▼
AMPDevicesAgent                          ← UI-Orchestrator, MobileRestore-SM
  ├─ AMRestorableDeviceRestore           ← Einstieg Restore
  ├─ AMDeviceEnterRecovery              ← aktiv BootedOS→Recovery (Lockdown)
  ├─ AMRecoveryModeDeviceSetAutoBoot/Reboot  ← aktiv in Recovery
  └─ AMRestorePerform{DFU,RecoveryMode,RestoreMode}Restore
        │
        ▼
MobileDevice.framework
  ├─ _AMRestorableStateMachine           ← interne Restorable-SM
  ├─ Mode-Proxies: BootedOS / DFU / Recovery / RestoreMode
  ├─ AMAuthInstallBundleCopyBuildIdentityForVariant
  ├─ AuthInstallRestoreBehavior / RecoveryOSVariant
  └─ Transition-Timer (TransitionTimeout, PRDoc-Override)
        │
        ▼
AMPDeviceDiscoveryAgent                  ← Events + passive DFU-Discovery
  ├─ handleRestorableDeviceEvent (ATTACHED/DISAPPEARED)
  ├─ AMRestorableDeviceRegisterForNotificationsForDevices
  └─ taDFU / deviceinterfaced (VID 0x05ac, viele PIDs)
        │
        ▼
IPSW (AudioAccessory5,1_*_Restore.ipsw)
  └─ BuildIdentities: Erase | Upgrade | Recovery Customer Install
```

**Abgrenzung MobileDeviceUpdater (Trace):** Host-Framework-Update (`board-id:0x22:chip-id:0x8006`), **kein** Durchlauf der MobileRestore-SM für Firmware.

---

## 3. Geräteklassifikation AudioAccessory5,1

### 3.1 Was der Host einordnet

| Feld | Wert | Quelle | Stufe |
|------|------|--------|-------|
| ProductType | `AudioAccessory5,1` | MobileDevice DeviceMap, IPSW | **[OK]** |
| DeviceClass | `AudioAccessory` | Trace, MobileDevice | **[OK]** |
| Board / Chip | BDID `0x22`, CPID `0x8006`, `b520ap` | IPSW, DeviceMap | **[OK]** |
| SDKPlatform | `appletvos` | DeviceMap | **[OK]** |
| USB Normal | PID **`0x12b0`** | Trace, ioreg | **[OK]** |
| ProductTypeID (IPSW) | **`0x22008006`** (DFU **und** Recovery) | `Restore.plist` | **[OK]** |
| Restorable-Attach | `ATTACHED BootedOS AudioAccessory` | Trace | **[OK]** |
| Sync-AMDevice | `unsupported device class "AudioAccessory"` | Trace | **[OK]** (nur Sync-Pfad) |

### 3.2 Entscheidungs-Strings (kein AudioAccessory-Ausschluss)

| Prüfung | Befund | Stufe |
|---------|--------|-------|
| `IsSoftwareRestoreOnlyDeviceClass(deviceClass) == false` | AudioAccessory **nicht** „nur Software-Restore“ | **[OK]** |
| `unknown family ID; using MobileRestore` | Fallback auf MobileRestore-SM | **[OK]** |
| `updateRestoreDeviceClass == kUpdateRestoreDeviceClassMobileDevice` | iPod-SM ausgeschlossen | **[OK]** |
| `(dfuProductTypeID != 0) XOR (recoveryProductTypeID != 0)` pro Family | genau eine ID gesetzt | **[OK]** |
| Literal `RequiresDFU` / `SupportsDFU` / `SupportsRecovery` | **nicht** in Binaries | **[OK]** Negativ |
| `AudioAccessory5,1`-Skip-Regel für Restore-SM | **nicht** gefunden | **[~]** |

### 3.3 Trace-Besonderheit (<REDACTED_NAME>)

```
14:51:10 ATTACHED BootedOS AudioAccessory
14:51:10 productTypeID = 0, productType = AudioAccessory5,1, deviceClass = AudioAccessory
14:51:10 failed to get product type from booted mode device  (kurz davor)
```

→ Restorable-Erkennung **[OK]**, aber **`productTypeID = 0`** bis Lockdown-Properties da sind **[OK]** Trace; Matching läuft über **`productType`-String** und DeviceMap **[~]**.

---

## 4. IPSW-Identity-Auswahl (Erase / Upgrade / RecoveryVariant)

Das ist **kein USB-Modus-Übergang**, sondern **Metadaten-Auswahl** in MobileDevice/AuthInstall.

| Identity | Variant-Name | RestoreBehavior | RecoveryVariant | Komponenten-Umfang |
|----------|--------------|-----------------|-----------------|-------------------|
| **Erase** | Customer Erase Install (IPSW) | `Erase` | → `Recovery Customer Install` | voller Satz (LLB, iBoot, OS AEA, …) |
| **Upgrade** | Customer Upgrade Install (IPSW) | (Upgrade) | → `Recovery Customer Install` | voller Satz |
| **Recovery** | Recovery Customer Install | `Erase` | — (ist selbst Recovery) | reduziert (iBSS/iBEC, Ramdisk, kleines OS AEA) |

**Host-Strings zur Auswahl:**

| String | Bedeutung | Typ |
|--------|-----------|-----|
| `Found AuthInstallRestoreBehavior and selecting behavior based on that.` | Verhalten schlägt Variant-String | **I** |
| `Found restore behavior %@ , removing the variant to use the defined behavior.` | Variant-Name wird durch Behavior ersetzt | **I** |
| `AuthInstallVariant not found in restore options` | Fehlerpfad | **I** |
| `AMAuthInstallSetRecoveryOSVariant` / `AuthInstallRecoveryOSVariant` | Recovery-OS-Identity an Restore koppeln | **I** |
| `Restore Behavior specified - skipping recovery variant` | kein Recovery-OS-Sidecar | **I** |
| `Couldn't find recovery OS variant in the restore variant` | Fehler/Fallback | **I** |
| `Info.RecoveryVariant` / `Info.VariantContents.DFU` | Manifest-Felder | **I** |

**AudioAccessory5,1:** alle drei Identities im IPSW vorhanden **[OK]**; welche der UI wählt (Erase vs Update), steuert **`AuthInstallRestoreBehavior`**/**`RestoreBehavior`**, nicht der USB-Modus direkt.

---

## 5. MobileRestore-Zustandsmaschine (AMPDevicesAgent)

Reihenfolge aus String-Extraktion (Binary-Reihenfolge, **[~]** Laufzeit-Reihenfolge):

```
[Queue/Download/Controller]
        │
        ▼
kRestoringWaitingForDFUToSecondDFURestore
kRestoringWaitingForSecondDFUAppearance
kRestoringWaitingForSecondDFUToRecoveryModeRestore
        │
        ▼
kRestoringWaitingForRecoveryModeAppearance
kRestoringWaitingForRecoveryToSecondRecoveryModeRestore
kRestoringWaitingForSecondRecoveryModeAppearance
kRestoringWaitingForSecondRecoveryToRestoreModeRestore
        │
        ▼
kRestoringWaitingForRestoreModeAppearance
kRestoringWaitingForRestoreModeRestore
        │
        ▼
kRestoringWaitingForMobileRestoreRestore
kRestoringWaitingForMobileRestoreCommitStashBag
        │
        ▼
kRestoringPreparingForReboot
kRestoringWaitingForPostRebootDFUOrRecoveryModeAppearance
        │
        ▼
(post-restore appearance — „Waiting for post-restore appearance“)
```

**SM-Auswahl:** `unknown family ID; using MobileRestore` + `AMPDevicesAgent: Using MobileRestore state machine` **[OK]**.

**Controller-Invarianten (nur ein Mode-Handle aktiv):**

```
(UInt32)(mDFUDeviceRef) + (UInt32)(mRecoveryDeviceRef) + (UInt32)(mRestorableDeviceRef) + (UInt32)(mMobileDeviceRef) == 1
restorableDeviceState != kAMRestorableDeviceStateUnknown
```

---

## 6. Übergangstabelle (Detail)

Legende **Aktion:** **A** aktiv · **W** warten · **I** Identity · **A+W** Befehl, dann Warten

| ID | Von | Nach | Auslöser / Bedingung | Erwartetes Gerät | USB / Klasse | Timeout / Fehler | Aktion |
|----|-----|------|---------------------|------------------|--------------|------------------|--------|
| **O0** | — | Restore queued | User startet Restore; IPSW geladen; `AMRestorableDeviceRestore` | BootedOS | `0x12b0`, AudioAccessory | Queue/Download/Controller-Timeouts | **I** + **A** (Restore starten) |
| **O1** | BootedOS | Identity gewählt | `AuthInstallRestoreBehavior` / Erase vs Upgrade; BuildManifest-Match `AudioAccessory5,1` | BootedOS | `0x12b0` | `AuthInstallVariant not found`; `Failed to locate build identity` | **I** |
| **T1** | BootedOS | DFU (1. Stufe) | SM `kRestoringWaitingForDFUToSecondDFURestore`; ggf. vorher aktiver Einstieg **[?]** | AMDFUModeDevice | PID **[?]**; Match-ID `0x22008006` | `Gave up waiting for device to transition`; `Device disappeared during transition`; `TransitionTimeout` / PRDoc-Override | **W** (+ **A?** EnterRecovery/PutIntoDFU intern **[?]**) |
| **T2** | DFU | DFU (2. Stufe) | `kRestoringWaitingForSecondDFUAppearance` | DFU | wie T1 | wie T1 | **W** |
| **T3** | DFU | Recovery (1.) | `kRestoringWaitingForSecondDFUToRecoveryModeRestore`; `AMRestorePerformDFURestore` sendet iBSS/iBEC | AMRecoveryModeDevice | Recovery-PID **[?]** | `Failed to restore device in DFU mode`; `AMDeviceEnterRecovery failed` | **A** (PerformDFU) + **W** |
| **T4** | BootedOS | Recovery | Alternative: `AMDeviceEnterRecovery` (Lockdown `EnterRecovery`) | AMRecoveryModeDevice | **[?]** | `Could not enter recovery mode`; `Can't get AMDeviceRef … not in BootedOS` | **A** |
| **T5** | Recovery | Recovery (2.) | `kRestoringWaitingForRecoveryToSecondRecoveryModeRestore` | Recovery | **[?]** | wie Transition-Timer | **W** |
| **T6** | Recovery | Recovery (steuern) | `AMPDevicesAgent: Entering recovery mode` → `SetAutoBoot(false)` + `Reboot` | Recovery | **[?]** | Assertion `kAMRestoreNoError` | **A** |
| **T7** | Recovery | RestoreMode | `kRestoringWaitingForSecondRecoveryToRestoreModeRestore` → `…RestoreModeAppearance` | AMRestoreModeDevice | **[?]** | `Can't return restore mode device from NULL restorable` | **W** (+ **A?** Recovery-Reboot) |
| **T8** | RestoreMode | Restore läuft | `kRestoringWaitingForRestoreModeRestore` → `AMRestorePerformRestoreModeRestore` | RestoreMode | **[?]** | `AMRestorePerformRestoreModeRestoreWithError failed` | **A** |
| **T9** | RestoreMode/BootedOS | MobileRestore | `kRestoringWaitingForMobileRestoreRestore` | RestoreMode / Ramdisk | **[?]** | MobileRestore-Fehler-Logs | **A** |
| **T10** | Restore | StashBag | `kRestoringWaitingForMobileRestoreCommitStashBag` | — | — | Commit-Fehler | **A** |
| **T11** | Restore | Reboot | `kRestoringPreparingForReboot`; `SetAutoBoot(true)` + `Reboot` | — | — | Reboot-Fehler | **A** |
| **T12** | Reboot | DFU oder Recovery | `kRestoringWaitingForPostRebootDFUOrRecoveryModeAppearance` | DFU **oder** Recovery | **[?]** | Post-Reboot-Timeout | **W** |
| **T13** | * | BootedOS | `AMPDevicesAgent: Waiting for post-restore appearance` | BootedOS | **`[~]` `0x12b0`** | `Duplicate BootedOS appearance!` | **W** |
| **D*** | * | Mode-Event | Discovery: `handleRestorableDeviceEvent: ATTACHED …` / DFU connected | jeweiliger Proxy | ECID-Match | `Ignoring … update/restore in progress` | **W** (Enumeration) |

### 6.1 BootedOS — Erkennung ohne Restore

| Schritt | Komponente | Bedingung | Aktion |
|---------|------------|-----------|--------|
| USB attach | usbmuxd → MobileDevice | PID `0x12b0` | **W** |
| AMDevice-Pfad | DiscoveryAgent | `deviceClass == AudioAccessory` → **ignore** Sync | **I** (Filter) |
| Restorable-Pfad | DiscoveryAgent | `handleRestorableDeviceEvent: ATTACHED BootedOS AudioAccessory` | **W** |
| Host-Support | MobileDeviceUpdater | `BootedOS mode device connected`; `NeedsUpdatedFramework` | **I** (kein Firmware-Restore) |

### 6.2 ProductTypeID-Matching (DFU vs Recovery)

| Regel | Quelle | Stufe |
|-------|--------|-------|
| IPSW listet **dieselbe** ID `0x22008006` für DFU **und** Recovery | `Restore.plist` | **[OK]** |
| Agent-Family: **entweder** DFU- **oder** Recovery-ProductTypeID ≠ 0 | AMPDevicesAgent-String | **[OK]** |
| Log: `Restorable product type ID is 0x%x` / `DFU product type ID is 0x%x` | MobileDevice | **[OK]** |
| Reverse-Map: `MobileDeviceReverseDFUProductTypeIDs` | AMPDevicesAgent | **[OK]** |

→ Der Host unterscheidet DFU vs Recovery über **Mode-Proxy + USB-PID/ProductTypeID zum Zeitpunkt des Events**, nicht über zwei verschiedene IPSW-IDs.

---

## 7. Aktiv vs. Warten vs. Identity — Zusammenfassung

| Mechanismus | Beispiele | Typ |
|-------------|-----------|-----|
| **Host fordert Übergang** | `AMDeviceEnterRecovery`; `AMRecoveryModeDeviceReboot`; `AMRestorePerform*Restore`; `AMRestorableDeviceRestore`; Factory-Log-Abort | **A** |
| **Host wartet auf Modus** | alle `kRestoringWaitingFor*`; `Creating timer to monitor transition`; DFU-Discovery (`Starting Device Discovery for DFU devices…`); `handleRestorableDeviceEvent` | **W** |
| **Host wählt nur Identity** | `AuthInstallRestoreBehavior`; `AMAuthInstallBundleCopyBuildIdentityForVariant`; `RecoveryVariant`; `AMBootedOSResolveSystemRestoreImageOptions` | **I** |

**Wichtig für AudioAccessory5,1:**

- **`PutIntoDFU`** ist **nicht** im AMPDevicesAgent-Pfad; CoreDevice kann es separat **[OK]** (`HOST_TRANSITION_API_ANALYSIS.md`).
- **`MREPutIntoDFU`** (AppleInternal) weak-linked in MobileDevice, auf Consumer-Mac **abwesend** **[OK]**.
- Der typische Finder-Restore = **`AMRestorableDeviceRestore`** + SM-**W**artezustände + punktuelle **A**-Perform-Aufrufe, nicht manuelles DFU-Poking.

---

## 8. Discovery-Agent — parallele Logik

| Funktion | Verhalten | Restore-relevant |
|----------|-----------|------------------|
| Restorable-Notifications | `registerForRestorableDeviceNotifications` / `handleRestorableDeviceEvent` | **W** — liefert ATTACHED BootedOS/DFU/Recovery/RestoreMode |
| DFU-IOKit-Discovery | `taDFU_deviceinterfaced_startDeviceDiscoveryForVIDPID`; PIDs `0x1280`, `0x1222`, … | **W** — lauscht, sendet keinen Mode-Wechsel |
| Klassen-Filter | `shouldIgnoreRestorableDeviceEvent`; `ignoring … unknown device class` | **I** |
| Erase-Modus | `AMPDeviceModeErase`; `clearing AMPDeviceModeErase` | **A** (separater Erase-Pfad, nicht IPSW-Restore) |
| Recovery-Text | `switching to recovery mode for device` | **[~]** — Log vorhanden, Trace ohne Event |

**Trace nach usbmuxd-Neustart (14:51:10):** sofortige Registrierung vieler DFU-PIDs **[OK]**; <REDACTED_NAME> bleibt **`0x12b0`** **[OK]**.

---

## 9. MobileDevice — interne Restore-Engine

| Baustein | Rolle |
|----------|-------|
| `_AMRestorableStateMachine` | interne SM; `AdvanceStateMachineAsync`, `InvestigateFailure` |
| `_AMRestorableDeviceGetStartingState` | Startzustand für Restore-Pfad **[OK]** Symbol |
| `AMRestorableDeviceRestore` / `…WithError` | Einstieg von AMPDevicesAgent |
| `AMRestorePerformDFURestore` | AuthInstall/iBSS/iBEC in DFU |
| `AMRestorePerformRecoveryModeRestore` | Recovery-Phase |
| `AMRestorePerformRestoreModeRestore` | Ramdisk/OS-Flash |
| Transition-Überwachung | `TransitionTimeout`; `Device Transition timeout has been overridden by PRDoc`; `Gave up waiting for device to transition from %@ state to %@ state` |
| Fehler „falscher Modus“ | `Can't restore device in this state - please reboot into Recovery or DFU` |
| Factory | `Device has uncollected factory logs, aborting restore…`; `Creating factory restore marker`; `SE,FactoryMode` |

**BootedOS-direkter Pfad:** `AMBootedOSResolveSystemRestoreImageOptions` existiert **[OK]** — ob AMPDevicesAgent ihn für HomePod statt DFU-Kette nutzt, ist **ohne Restore-Lauf [?]**.

---

## 10. Keyword-Suche (Anforderung §3)

| Suchbegriff | Treffer | Bedeutung für AudioAccessory5,1 |
|-------------|---------|--------------------------------|
| **AudioAccessory** | MobileDevice DeviceMap, AMPAgents, Trace | **[OK]** voll integriert (Restorable) |
| **ProductType 5,1** | `AudioAccessory5,1` in MobileDevice + IPSW | **[OK]** |
| **DeviceClass** | `AudioAccessory`; `IsSoftwareRestoreOnlyDeviceClass == false` | **[OK]** kein Restore-only-Exclusion |
| **SupportsDFU / RequiresDFU / SupportsRecovery** | **keine** Literal-Strings | Entscheidung über SM + ProductTypeIDs **[OK]** Negativ |
| **EnterRecovery** | Lockdown-Request; AMPDevicesAgent-Import | **[OK]** aktiver Recovery-Einstieg |
| **PutIntoDFU** | MobileDevice-Export; **nicht** AMPDevicesAgent | **[OK]** separater CoreDevice-Pfad |
| **AppleInternal / MREPutIntoDFU** | weak in MobileDevice; dylib **fehlt** auf Consumer-Mac | **[OK]** optional/intern |
| **manufacturing / factory** | Factory-Logs-Abort; `SE,FactoryMode`; Factory-Restore-Marker | **[~]** eher Fabrik/Internal |
| **restore behavior** | `AuthInstallRestoreBehavior`, `RestoreBehavior`, `Found restore behavior` | **[OK]** Identity-Steuerung |
| **state transition** | `Transitioning`, `TransitionTimeout`, `Gave up waiting…` | **[OK]** |

---

## 11. Trace-Bezug (`homepod_trace_20260711_124904`)

| Beobachtet | Nicht beobachtet |
|------------|------------------|
| `BootedOS mode device connected` (MobileDeviceUpdater) | `AMPDevicesAgent: Using MobileRestore state machine` |
| `ATTACHED BootedOS AudioAccessory` | `AMRestorePerform*` / `Entering recovery mode` |
| `product ID = 0x12b0`; kein PID-Wechsel | `kRestoringWaitingFor*` States |
| DFU-PID-Discovery registriert (viele PIDs) | DFU/Recovery mode device connected (HomePod) |
| Host-Paket `MobileDeviceOnDemand` (DeviceSupport) | IPSW-Firmware-Flash |

**Fazit Trace:** Orchestrator-**Entscheidungsbaum** ist statisch belegt; **Laufzeit-Übergänge** für <REDACTED_NAME> fehlen, weil kein Firmware-Restore gestartet wurde **[OK]**.

---

## 12. Entscheidungsbaum (AudioAccessory5,1, rekonstruiert)

```
Restore-Anfrage (Finder)
        │
        ├─ Gerät BootedOS? ──no──► Can't restore … please reboot into Recovery or DFU
        │         │
        │        yes
        │         ├─ Identity: AuthInstallRestoreBehavior → Erase | Upgrade (+ RecoveryVariant Metadaten)
        │         │
        │         ▼
        │   AMRestorableDeviceRestore
        │         │
        │         ▼
        │   MobileRestore SM (AMPDevicesAgent)
        │         │
        │    ┌────┴────┐
        │    │         │
        │  [A?]       [W] warte DFU-Appearance (kRestoringWaitingFor*DFU*)
        │ EnterRecovery?   │
        │    │         │
        │    └────┬────┘
        │         ▼
        │   [W] Recovery-Appearance → [A] PerformDFU / Recovery-Reboot
        │         ▼
        │   [W] RestoreMode-Appearance → [A] PerformRestoreModeRestore
        │         ▼
        │   [A] MobileRestoreRestore → CommitStashBag → Reboot
        │         ▼
        │   [W] Post-Reboot DFU|Recovery → [W] BootedOS (0x12b0)
        │
        └── (parallel) Discovery: ATTACHED events, DFU PID poll — nur [W]
```

**Offene Runtime-Frage [?]:** Ob AudioAccessory5,1 den **DFU-Zweig** der SM tatsächlich durchläuft oder einen **BootedOS→Recovery→RestoreMode**-Shortcut nutzt — beides ist im Code vorgesehen, für HomePod nicht beobachtet.

---

## 13. Grenzen

- Keine Disassembly der SM-Zustandsfunktionen; Übergangsreihenfolge aus **String-Namen** **[~]**.
- Keine numerischen Werte für `TransitionTimeout` (außer PRDoc-Override-Hinweis).
- HomePod-DFU/Recovery-USB-PIDs unbekannt **[?]** (K2/K3).
- `RequiresDFU`-Style-Flags existieren nicht als lesbare Strings — vermutlich StartingState-Enum intern.

---

## 14. Querverweise

| Dokument | Inhalt |
|----------|--------|
| `docs/HOST_STATE_MACHINE_ANALYSIS.md` | Gesamt-SM, T1–T7 |
| `docs/HOST_TRANSITION_API_ANALYSIS.md` | PutIntoDFU / EnterRecovery Caller |
| `docs/IPSW_ANALYSIS.md` §1b | fehlende Übergänge K1–K12 |
| `docs/RESTORE_PATH_ANALYSIS.md` | Erkennung → IPSW-Match |
| `~/Desktop/homepod_trace_20260711_124904/DDI_ANALYSIS.md` | tvOS_DDI vs AudioAccessory (paralleler Pfad, nicht Restore-SM) |

---

## 15. Artefakte

| Pfad | Inhalt |
|------|--------|
| `exports/restore_orchestrator/orchestrator_strings.txt` | gefilterte Agent/MobileDevice-Strings |
| `exports/restore_orchestrator/decision_strings.txt` | Behavior/Variant/SM-Strings |
| `exports/restore_orchestrator/mobiledevice_symbols.txt` | Restore-Exports |
| `exports/ipsw_AudioAccessory5,1_23L471/meta/identities.json` | drei BuildIdentities |
