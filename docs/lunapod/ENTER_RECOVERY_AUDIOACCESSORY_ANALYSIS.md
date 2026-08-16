# AMDeviceEnterRecovery — Aufrufpfad für AudioAccessory5,1

**Ziel:** Statische Rekonstruktion des **`AMDeviceEnterRecovery`-Pfads** für HomePod mini (`AudioAccessory5,1`).  
**Methode:** nur Lesen (strings, nm, otool-Disassembly auf `MobileDevice.framework` arm64e-Slice, AMPDevicesAgent-Strings, IPSW/Trace-Metadaten).  
**Constraints eingehalten:** keine API-Aufrufe, keine Gerätebefehle, kein Restore-Start.

Vertrauensstufen: **`[OK]`** belegt · **`[~]`** plausibel/rekonstruiert · **`[?]`** offen ohne Runtime

**Artefakte:** `exports/tmp_MobileDevice_arm64e.dylib`, `exports/host_transition_api/`, `exports/restore_orchestrator/`, `docs/HOST_TRANSITION_API_ANALYSIS.md`, `docs/RESTORE_ORCHESTRATOR_DECISION_ANALYSIS.md`, `docs/STARTING_STATE_AND_USB_IDS.md`

---

## 1. Kurzfazit

| Frage | Antwort für AudioAccessory5,1 |
|-------|-------------------------------|
| Wer ruft `AMDeviceEnterRecovery` auf? | **Ein externer Importer:** `AMPDevicesAgent` (`nm -u`). **Intern zusätzlich:** `AMBootedOSDeviceProxy::Restore` in MobileDevice |
| Lockdown-Transport | **Haupt-lockdown-Verbindung** (`com.apple.mobile.lockdown` über usbmux), **kein** `StartService` zu ramrod/restored |
| Angefordertes Lockdown-Request | **`Request = EnterRecovery`** (Top-Level-Request wie `StartSession` / `Reboot`) |
| Session nötig? | **Ja** — bei `kAMDPasswordRequiredError` wird Session (ggf. nach Pairing) gestartet, dann erneut gesendet |
| AudioAccessory5,1 ausgeschlossen? | **Nein** — DeviceMap-Eintrag, Restorable-Pfad, kein Skip-String gefunden |
| Erfolg → Re-Enumeration | BootedOS (`0x12b0`) verschwindet → **`Recovery mode device connected with ECID`** → SM-Nudge |
| Fehlschlag → Orchestrator | Restore-Fehler, Transition-Timeout, **Abbruch** — **kein** statischer DFU-Fallback nach EnterRecovery-Fehler |
| Danach warten auf Recovery oder DFU? | **Bei Erfolg/Erwartung:** **`kRestoringWaitingForRecoveryModeAppearance`**. DFU-Warte-States existieren parallel in der SM, werden aber **nicht** als direkter Ersatz bei EnterRecovery-Fehler belegt |

---

## 2. Aufrufpfad (zwei Einstiege, eine API)

```
Finder / Apple Devices
        │
        ▼
AMPDevicesAgent  ─────────────────────────────────────────────┐
  AMRestorableDeviceRestore                                     │
  MobileRestore-SM (kRestoringWaitingForRecoveryModeAppearance) │
        │                                                       │
        ├─ [Pfad A] direkt im Agent                             │
        │     AMDeviceConnectAndStartSession                      │
        │           │                                             │
        │           ▼ (Fehler: AMDeviceConnectAndStartSession     │
        │                    failed (0x%08X))                   │
        │     AMDeviceEnterRecovery                               │
        │           │ (Fehler: AMDeviceEnterRecovery failed       │
        │           │          (0x%08X))                          │
        │           ▼                                             │
        │                                                       │
        └─ [Pfad B] über MobileDevice-SM ─────────────────────────┘
              Preparing For Device Recovery
              AMBootedOSDeviceProxy::Restore
                    │ (Log: Entering recovery mode)
                    AMDeviceConnect (intern)
                    AMDeviceEnterRecovery
                    │ (Fehler: Failed to put booted OS device
                    │          into recoverymode: 0x%08x (%s))
                    AMDeviceDisconnect
                          │
                          ▼
              USB Re-Enumeration (passiv)
              __thr_AMRecoveryDeviceConnected
              Found known device, nudging state machine
                          │
                          ▼
              AMPDevicesAgent wartet Recovery-Appearance
              (kRestoringWaitingForRecoveryModeAppearance)

── separater Pfad (NICHT AMDeviceEnterRecovery) ──
AMPDevicesAgent: Entering recovery mode, device %p
  → AMRecoveryModeDeviceSetAutoBoot(false)
  → AMRecoveryModeDeviceReboot
  (nur wenn mRecoveryDeviceRef bereits existiert)
```

**Abgrenzung:** Der String `AMPDevicesAgent: Entering recovery mode` gehört zum **Recovery-Device-Reboot** (AutoBoot/Reboot), **nicht** zum Lockdown-Request `EnterRecovery`. Der unprefixed String `Entering recovery mode` steht nur in **MobileDevice** und unmittelbar vor `_AMDeviceEnterRecovery` in `AMBootedOSDeviceProxy::Restore`.

---

## 3. Lockdown-Session und angeforderter Service

### 3.1 Transport und Verbindung

| Aspekt | Befund | Stufe |
|--------|--------|-------|
| Dienstname | `com.apple.mobile.lockdown` (String-Nachbarschaft zu `EnterRecovery`, `StartSession`, `SessionID`) | **[OK]** |
| Mechanismus | `_lockconn_send_message` / `_lockconn_receive_message` auf bestehender Lockdown-Verbindung (`AMDevice` @ +0x38, Session @ +0x40) | **[OK]** Disassembly `_send_enter_recovery` |
| Separater Daemon-Service | **Nein** — `EnterRecovery` steht in derselben Request-Gruppe wie `StartSession`, `Reboot`, **nicht** bei `StartService`/`Service`/`Port` | **[OK]** strings |
| usbmux | Vorausgesetzt (Agent-Entitlement `network-outbound` → `usbmuxd`) | **[OK]** |

### 3.2 Lockdown-Nachricht (_send_enter_recovery)

Disassembly von `_CreateMessageDict` + `_send_enter_recovery`:

```text
_CreateMessageDict(EnterRecovery) →
  { Request: EnterRecovery, Type: EnterRecovery, Label: <getprogname()> }
_send_enter_recovery →
  _lockconn_send_message(device, dict)
  _lockconn_receive_message(device, &reply)
  Antwort: Error-Feld → __ConvertLockdowndError
```

| Lockdown-Key | Rolle | Stufe |
|--------------|-------|-------|
| `Request` | Top-Level-Request-Name | **[OK]** |
| `EnterRecovery` | Request-Wert (cfstring-Argument an `_CreateMessageDict`) | **[OK]** |
| `Type` | Zweiter Dictionary-Eintrag (ebenfalls EnterRecovery-Kontext) | **[OK]** Disassembly |
| `Label` | Host-Programmname (`getprogname()`) | **[OK]** Disassembly |
| `Error` / Lockdown-Fehlerstrings | Antwort-Parsing via `__ConvertLockdowndError` (`Success`, `SessionInactive`, `GetProhibited`, …) | **[OK]** |

**Kein** `StartService` mit `com.apple.mobile.ramrod` oder `com.apple.mobile.restored` auf diesem Pfad — diese Strings existieren im Framework, gehören aber zu anderen Restore-Phasen (Perform*-Restore).

### 3.3 Session-Ablauf in `_AMDeviceEnterRecovery`

Rekonstruierte Logik (arm64e-Disassembly @ `0x12354c`):

```
1. AMDevice gültig? (Flag @ +0x94, bit 0) — sonst Fehler
2. mutex lock
3. _send_enter_recovery()
4. if Ergebnis == kAMDPasswordRequiredError (0xE800001E):
       AMDeviceStartSession()
       if Session scheitert → AMDevicePairWithCallback() → AMDeviceStartSession()
       _send_enter_recovery() erneut
5. mutex unlock
6. Fehler → Log: Could not enter recovery mode for device %u: %s
```

| Schritt | String bei Fehler | Stufe |
|---------|-------------------|-------|
| Pairing | `Failed to pair with device %u: %s` | **[OK]** |
| Session | `Failed to start session with device %u: %s` | **[OK]** |
| Timeout Antwort | `Timed out receiving message from device %u, resetting connection.` → Disconnect/Reconnect/Session-Retry | **[OK]** |
| Agent-Vorlauf | `AMDeviceConnectAndStartSession failed (0x%08X)` **vor** EnterRecovery | **[OK]** AMPDevicesAgent |

**AudioAccessory5,1 (<REDACTED_NAME>, Trace):** Lockdown-Session für `GetValue`/`DeviceSupportsLockdown` funktionsfähig **[OK]** Inventar — Voraussetzung für EnterRecovery erfüllt, **ohne** dass EnterRecovery ausgeführt wurde **[OK]** Negativ.

---

## 4. DeviceClass- und ProductType-Prüfungen

### 4.1 AudioAccessory5,1 im Host-Modell

| Prüfung | Befund | Stufe |
|---------|--------|-------|
| DeviceMap | `AudioAccessory5,1`, BoardID `0x22`, ChipID `0x8006`, SDKPlatform `appletvos` | **[OK]** |
| DeviceClass | `AudioAccessory` | **[OK]** Trace + strings |
| Restorable-Attach | `ATTACHED BootedOS AudioAccessory` | **[OK]** Trace |
| Sync-AMDevice | `unsupported device class "AudioAccessory"` — **nur Sync-Pfad**, nicht Restorable | **[OK]** |
| `IsSoftwareRestoreOnlyDeviceClass(deviceClass) == false` | AudioAccessory **nicht** „Software-Restore-only“ | **[OK]** |
| EnterRecovery-Skip für AudioAccessory | **Nicht gefunden** | **[~]** |
| AMDeviceRef-Gate | `Can't get AMDeviceRef since device is not in state kAMRestorableDeviceStateBootedOS` | **[OK]** — EnterRecovery-Pfad setzt BootedOS voraus |
| ProductTypeID (IPSW) | **`0x22008006`** für DFU **und** Recovery in `Restore.plist` | **[OK]** |
| Agent-Family-Regel | `(dfuProductTypeID != 0) XOR (recoveryProductTypeID != 0)` — genau eine ID pro Familie | **[OK]** AMPDevicesAgent-String |
| USB BootedOS | PID **`0x12b0`**, registration class **`0x20`** | **[OK]** Trace |

### 4.2 Prüfungen innerhalb von `_AMDeviceEnterRecovery`

Die Funktion selbst enthält **keine** explizite `ProductType`- oder `AudioAccessory`-Verzweigung in der Disassembly — Gating erfolgt über:

- gültiges `AMDeviceRef` (Flag +0x94),
- funktionierende Lockdown-Verbindung/Session,
- Lockdown-Antwort (`Error`-Feld).

Gerätespezifische Ablehnung würde vom **Gerät/Lockdown** kommen (`GetProhibited`, `Unsupported`, …), nicht aus einem Host-String „skip AudioAccessory“.

### 4.3 BootedOS-Restore-Pfad (AMBootedOSDeviceProxy::Restore)

Vor dem EnterRecovery-Aufruf (@ `0xf4824` … `0xf546c`) liest der Proxy Lockdown-Werte (Partition/Restore-Optionen, BoardConfig, Stashbag-Checks). Das ist **Restore-Vorbereitung**, keine ProductType-Sperre. ProductType-Matching für IPSW/Identity passiert **parallel** über AuthInstall/BuildManifest (`AudioAccessory5,1`, `b520ap`).

---

## 5. API-Availability / Gating

### 5.1 Framework-Mechanismus

| Element | Befund | Stufe |
|---------|--------|-------|
| `AMRestorableDeviceCopyAPIAvailability` | Symbol in MobileDevice; Thread `_thr_AMRestorableDeviceCopyAPIAvailability` | **[OK]** nm |
| Notification | `Device:%p API Availability incoming changes:%@`, Werte **`Available`** / **`Not Available`** | **[OK]** |
| Fehler | `Unsupported API`, `Can't copy API availability for a device that is not currently available` | **[OK]** |
| Blacklist | `Blacklist`, `kAMDAppBlacklistedError`, `AppBlacklisted` — **App-Install-Kontext**, nicht EnterRecovery | **[OK]** |
| Device-Familie | `kAMDDeviceFamilyNotSupported` — generischer AMD-Fehlercode | **[OK]** |
| Lockdown-Fähigkeit | `DeviceSupportsLockdown` (in MobileDeviceUpdater/IX-Kontext) | **[OK]** |

### 5.2 EnterRecovery-spezifisches Gating

| Beobachtung | Bewertung |
|-------------|-----------|
| String **`EnterRecovery`** erscheint als Lockdown-Request **und** in der Nähe von `Available`/`apiAvailability`-Infrastruktur | **[~]** API-Availability-Dict **kann** EnterRecovery abbilden; exakte Key-Liste nicht statisch extrahiert |
| Kein String „EnterRecovery not available for AudioAccessory“ | **[~]** |
| `AMPDevicesAgent` importiert `_AMDeviceEnterRecovery` und loggt Fehler — kein `#ifdef`-Stub | **[OK]** |
| CoreDevice `EnterDFUCapability` / `PutIntoDFU` | **Separater Pfad**, nicht EnterRecovery-Gating | **[OK]** |

**Fazit Gating:** EnterRecovery ist eine **allgemeine MobileDevice-API** im Restorable-Stack; AudioAccessory5,1 ist **nicht** aus der DeviceMap ausgeschlossen. Ob das **Gerät** den Lockdown-Request ablehnt, ist ohne Live-Aufruf **[?]**.

---

## 6. Mögliche Fehlercodes

### 6.1 AMD-Basisraum (`0xE8000000 + n`)

Relevante Codes aus String-Enum und Disassembly:

| Code | Name | Kontext EnterRecovery |
|------|------|------------------------|
| `0xE8000000` | `kAMDSuccess` | Erfolg |
| `0xE8000008` | `kAMDInvalidArgumentError` | NULL/ungültiges AMDevice (Flag +0x94) |
| `0xE800000C` | `kAMDNotConnectedError` | Keine Verbindung |
| `0xE800000D` | `kAMDTimeOutError` | Receive-Timeout → Reconnect-Pfad |
| `0xE8000015` | `kAMDInvalidResponseError` | Antwort ohne `Error`-String |
| `0xE800001E` | `kAMDPasswordRequiredError` | **Session-Retry-Pfad** in `_AMDeviceEnterRecovery` |
| `0xE800001F` | `kAMDUserDeniedPairingError` | Pairing |
| `0xE8000024` | `kAMDSessionInactiveError` | Session |
| `0xE8000025+` | Lockdown-Fehler aus Antwort | `GetProhibited`, `MissingSessionID`, `SessionInactive`, … via `__ConvertLockdowndError` |

### 6.2 Log-Zeilen (Host-seitig)

| Quelle | Format |
|--------|--------|
| MobileDevice | `Could not enter recovery mode for device %u: %s` |
| MobileDevice | `Failed to put booted OS device into recoverymode: 0x%08x (%s)` |
| MobileDevice | `Failed to start session with device %u: %s` / `Failed to pair with device %u: %s` |
| MobileDevice | `Timed out receiving message from device %u, resetting connection.` |
| AMPDevicesAgent | `AMDeviceConnectAndStartSession failed (0x%08X)` |
| AMPDevicesAgent | `AMDeviceEnterRecovery failed (0x%08X)` |
| AMPDevicesAgent | `AMPDevicesAgent: Restore error %d` / `restore error %d (%s)` |

### 6.3 SM-/Transition-Fehler (nach EnterRecovery-Aufruf)

| String | Bedeutung |
|--------|-----------|
| `Device disappeared during transition` | Gerät kam nach Mode-Wechsel nicht wieder |
| `Gave up waiting for device to transition from %@ state to %@ state.` | Transition-Timer abgelaufen |
| `TransitionTimeout` / `Timer fired to timeout transitioning device` | Timeout-Mechanismus |
| `State is now set to error: %@` | SM in Fehlerzustand |
| `Device error does not exist so report an unknown failure` | Generischer Restore-Abbruch |

---

## 7. Erwartete Re-Enumeration nach Recovery

### 7.1 Erfolgssequenz (statisch rekonstruiert)

```
AMDeviceEnterRecovery erfolgreich
        │
        ├─ AMDeviceDisconnect (BootedOS-Lockdown)
        │
        ▼
USB: BootedOS PID 0x12b0 verschwindet  [OK BootedOS]
        │
        ▼
Neues USB-Gerät: Recovery-Modus
        │
        ├─ _AMRecoveryDeviceConnected / __thr_AMRecoveryDeviceConnected
        ├─ Log: Recovery mode device connected with ECID: 0x%lX
        ├─ ECID-Match zum bekannten RestorableDevice
        └─ Found known device, nudging state machine.
        │
        ▼
AMPDevicesAgent: kRestoringWaitingForRecoveryModeAppearance
        │
        └─ ggf. AMPDevicesAgent: Entering recovery mode (Recovery-Reboot-Pfad)
```

| Aspekt | AudioAccessory5,1 | Stufe |
|--------|-------------------|-------|
| Recovery-USB-PID | **Nicht** für HomePod mini belegt (generische iOS-PIDs `0x128x` nur Discovery-Poll) | **[?]** |
| ProductTypeID bei Recovery-Attach | **`0x22008006`** (IPSW) — Host unterscheidet Mode über Proxy + Event, nicht über zwei IPSW-IDs | **[OK]** |
| Trace <REDACTED_NAME> | Kein `Recovery mode device connected` (kein Restore/EnterRecovery-Lauf) | **[OK]** Negativ |

### 7.2 Discovery-Nebenpfad

`AMPDeviceDiscoveryAgent`: `switching to recovery mode for device %{public}@` — passt zu passivem Mode-Wechsel-Event, nicht zum Lockdown-Send selbst **[OK]**.

---

## 8. Restore-Orchestrator bei Fehlschlag

### 8.1 Direkte Folgen des EnterRecovery-Fehlers

| Schicht | Verhalten | Stufe |
|---------|-----------|-------|
| `_AMDeviceEnterRecovery` | Gibt AMD-Fehlercode zurück; loggt „Could not enter recovery mode…“ | **[OK]** |
| `AMBootedOSDeviceProxy::Restore` | Log „Failed to put booted OS device into recoverymode…“; Restore-Operation fehlgeschlagen | **[OK]** |
| AMPDevicesAgent (Pfad A) | Assertion/Log `AMDeviceEnterRecovery failed (0x%08X)` | **[OK]** |
| `_AMRestorableDeviceInvestigateFailure` | Diagnose-Hilfsfunktion (Panic/Serial/BoardID-Hinweise) — **kein** automatischer Retry über anderen Mode | **[OK]** Disassembly |

### 8.2 State-Machine / UI-Orchestrator

| Ereignis | Folge | Stufe |
|----------|-------|-------|
| Kein Recovery-Attach innerhalb Transition-Timer | `Gave up waiting for device to transition…`, `TransitionTimeout` | **[OK]** |
| USB-Verlust während Transition | `Device disappeared during transition` | **[OK]** |
| Restore-Abbruch | `AMPDevicesAgent: Restore error %d`, `AMPDevicesAgent: Quitting while in state %@` | **[OK]** |
| SM-Fehlerzustand | `State is now set to error: %@` | **[OK]** |
| Post-Failure-Diagnose | `_AMRestorableDeviceInvestigateFailure`: Panic-Check, ggf. „Unable to contact the device over USB after a failed restore“ | **[OK]** strings |

**Nicht gefunden:** String oder Disassembly-Zweig „EnterRecovery failed → PutIntoDFU“ / „fallback to DFU wait“.

---

## 9. Wird danach auf Recovery oder DFU gewartet?

### 9.1 Normalfall (EnterRecovery-Erwartung)

| Zustand | Komponente | Stufe |
|---------|------------|-------|
| `kRestoringWaitingForRecoveryModeAppearance` | AMPDevicesAgent MobileRestore-SM | **[OK]** |
| `Preparing For Device Recovery` | MobileDevice Standard-SM erster Schritt ab BootedOS | **[OK]** |
| Controller-Invariante in Recovery-Warte-States | `(mState == kUpdating) \|\| (mState == kRestoringWaitingForRecoveryModeAppearance) \|\| …` | **[OK]** |

→ Nach ** erfolgreichem** EnterRecovery-Aufruf ist der **primäre Warte-Modus Recovery**, nicht DFU.

### 9.2 DFU-Warte-States (parallel im Design, anderer Trigger)

| Zustand | Bedeutung | Stufe |
|---------|-----------|-------|
| `kRestoringWaitingForDFUToSecondDFURestore` | DFU-Phase der MobileRestore-SM | **[OK]** |
| `kRestoringWaitingForSecondDFUAppearance` | Zweite DFU-Stufe | **[OK]** |
| `__kAMRestorableStateMachineBootedOSForceDFUStates` | **Separate** SM-Tabelle neben `BootedOSStates` | **[OK]** Daten @ `0x495bf8`/`0x495c1c` |
| Restore-Option `forceDFU` | Erzwingt DFU-Pfad (eigene State-Tabelle) | **[OK]** STARTING_STATE-Doc |

### 9.3 Fehlschlag-Szenario

```
EnterRecovery fehlgeschlagen
        │
        ├─ KEIN Recovery-Attach → Transition-Timer
        │
        ▼
Gave up waiting … / Restore error / Quitting while in state …
        │
        └─ Abbruch (Error-State)
        
        ✗ kein statisch belegter Übergang zu kRestoringWaitingFor*DFU*
          als Reaktion auf EnterRecovery-Fehler
```

| Frage | Antwort |
|-------|---------|
| Bei EnterRecovery-**Erfolg**, worauf wartet der Orchestrator? | **Recovery** (`kRestoringWaitingForRecoveryModeAppearance`) |
| Bei EnterRecovery-**Fehlschlag**, worauf wartet er? | **Nicht** gezielt Recovery oder DFU — **Timeout/Error/Abbruch** |
| Kann DFU trotzdem Teil des Gesamt-Restores sein? | **Ja**, über **Standard-SM-Schritte** oder **`forceDFU`**, unabhängig vom EnterRecovery-Fehler-Fallback (der **nicht** belegt ist) **[~]** |

---

## 10. Einordnung AudioAccessory5,1

| Aspekt | Bewertung |
|--------|-----------|
| API vorgesehen? | **Ja** — gleicher Restorable-/Lockdown-Stack wie iOS-Geräte, DeviceMap-Eintrag **[OK]** |
| Voraussetzungen <REDACTED_NAME> (Trace) | Gepairt, BootedOS `0x12b0`, Lockdown erreichbar, `OSInstallEnvironment=false` **[OK]** |
| Runtime EnterRecovery | **Nicht beobachtet** **[OK]** Negativ |
| USB Recovery-PID | **Unbekannt** **[?]** |
| Erfolgswahrscheinlichkeit am Gerät | **Offen** — Lockdown-Antwort auf `EnterRecovery` ohne Live-Versuch nicht verifizierbar **[?]** |

---

## 11. Daten-Extrakt: BootedOS State-Machine-Tabellen

Raw-Dump `__DATA __data` (MobileDevice arm64e):

**`__kAMRestorableStateMachineBootedOSStates` @ `0x495bf8`:**

```text
(4,1,1,2) (2,1,3,1) (1,4,1,1) (1,2,0,2) (2,0,3,1)
(1,1,2,0) (2,2,0,3) (1,1,2,2) (0,3,1,1)
```

**`__kAMRestorableStateMachineBootedOSForceDFUStates` @ `0x495c1c`:** separate Tabelle (beginnt mit `(1,2,0,2) …`).

→ Bestätigt: **BootedOS-Standard** und **Force-DFU** sind **zwei Pfade**; EnterRecovery gehört zum Standard-Recovery-Vorbereitungspfad (`Preparing For Device Recovery`), nicht zum Force-DFU-Zweig **[OK]**.

Starting-State-Namen (Log): `Recovery`, `Restore OS`, `Ramrod OS`, `Booted OS`, `Port DFU`, `Unknown` — <REDACTED_NAME> aus BootedOS → **`Starting State: Booted OS`** (Index 3 aus `deviceState`-Lookup) **[~]**.

---

## 12. Grenzen

- Kein Live-Restore und kein EnterRecovery-Aufruf an <REDACTED_NAME>.
- Recovery-USB-PID für AudioAccessory5,1 unbekannt.
- Exakte API-Availability-Keys pro API nicht vollständig dekodiert (nur Infrastruktur-Strings).
- Ob AMPDevicesAgent **Pfad A** und MobileDevice **Pfad B** im selben Restore **beide** laufen oder exclusiv, ist aus Strings allein nicht eindeutig **[~]** — beide enden in `_AMDeviceEnterRecovery`.
- Numerische Transition-Timeout-Werte nicht extrahiert (PRDoc-Override-Hinweis existiert).

---

## 13. Quellenverzeichnis

| Quelle | Inhalt |
|--------|--------|
| `exports/tmp_MobileDevice_arm64e.dylib` | Disassembly `_AMDeviceEnterRecovery`, `_send_enter_recovery`, `AMBootedOSDeviceProxy::Restore` |
| `exports/host_transition_api/summary_callers.txt` | EnterRecovery ← AMPDevicesAgent |
| `exports/host_transition_api/context_windows.txt` | String-Nachbarschaft Agent vs. MobileDevice |
| `exports/host_transition_api/focused_transitions.txt` | SM-States, AudioAccessory, Imports |
| `exports/restore_orchestrator/orchestrator_strings.txt` | Transition-/Fehler-Strings |
| `docs/HOST_TRANSITION_API_ANALYSIS.md` | API-Caller, Session-Voraussetzungen |
| `docs/RESTORE_ORCHESTRATOR_DECISION_ANALYSIS.md` | SM-Übersicht, Übergangstabelle T4 |
| `docs/STARTING_STATE_AND_USB_IDS.md` | StartingState, forceDFU, USB `0x12b0` |
| Trace `homepod_trace_20260711_124904` | BootedOS-Attach, kein EnterRecovery |
