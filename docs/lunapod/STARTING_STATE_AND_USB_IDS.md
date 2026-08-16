# StartingState und USB-Kennungen — AudioAccessory5,1

**Ziel:** Offene Punkte aus `docs/RESTORE_ORCHESTRATOR_DECISION_ANALYSIS.md` statisch schließen.  
**Methode:** strings/nm/otool auf Host-Binaries (arm64e-Slice), IPSW-Plists, vorhandene Traces/Sweeps, lokaler **ioreg** / **lsusb** / **devicectl**-Output (BootedOS-Baseline). Keine Geräte-APIs, kein Restore.  
**Artefakte:** `exports/tmp_MobileDevice_arm64e.dylib` (dünner arm64e-Extrakt für Tabellen-Dump); ioreg/lsusb/devicectl-Erfassung Jul 2026

Vertrauensstufen: **`[OK]`** · **`[~]`** · **`[?]`**

---

## 1. Kurzfazit

| Frage | Ergebnis |
|-------|----------|
| Wo wird StartingState bestimmt? | **`_AMRestorableDeviceGetStartingState`** liest **`deviceState`** am Restorable-Proxy (**Offset +0x34**) und mappt über eine **Lookup-Tabelle** — **nicht** über ProductTypeID/Erase/Upgrade |
| BootedOS → definierter Start? | **Ja:** DeviceState **3** → StartingState **3** („Booted OS“) **[OK]** Disassembly |
| Beeinflussen Erase/Upgrade/RecoveryVariant den Start? | **Nein** direkt; sie steuern **AuthInstall-Identity** vor/nach SM-Erstellung **[OK]** Strings |
| DFU-Zweig zwingend? | **Nein** als globaler Zwang; **optional** über Restore-Option **`forceDFU`**; AMP-SM kann DFU-Warte states durchlaufen, MobileRestore-SM startet modusabhängig **[~]** |
| HomePod DFU-/Recovery-USB-PID | BootedOS **`0x12B0`** und Recovery **`0x1281`** lokal **[OK]** bestätigt; RestoreOS **`0x12AC`** (Trace 142207); DFU **[?]** |

---

## 2. Priorität 1 — StartingState

### 2.1 Architektur: zwei Ebenen

| Ebene | Komponente | Rolle bei Start |
|-------|------------|-----------------|
| **MobileDevice** | `_AMRestorableStateMachine` | Ermittelt **StartingState** aus aktuellem **Device Mode**; baut **standard** oder **custom** SM (`RestoreStateInfo`) |
| **AMPDevicesAgent** | MobileRestore-SM (`kRestoringWaitingFor*`) | UI-Orchestrator **darüber**; importiert **`_AMRestorableDeviceGetState`**, **nicht** `GetStartingState` **[OK]** nm |

---

### 2.2 `_AMRestorableDeviceGetStartingState` — Mechanismus

| Feld | Wert | Stufe |
|------|------|-------|
| Binary | `MobileDevice.framework` / `MobileDevice` (arm64e) | **[OK]** |
| Symbole | `_AMRestorableDeviceGetStartingState`, `_AMRestorableDeviceGetStartingStateWithVersion` | **[OK]** nm |
| Thread-Funktion | `__thr_AMRestorableDeviceGetStartingState` | **[OK]** otool |
| Eingabe | `restorableDevice->proxy->deviceState` (**`ldr w8, [x8, #0x34]`**) | **[OK]** otool |
| Default-Mapping | Lookup `@ __TEXT+0x3145bc`: `startingState = table[deviceState]` | **[OK]** otool + Dump |
| Versioniert | `GetStartingStateWithVersion`: Tabelle vom **Caller** (`x19`) | **[OK]** otool |

**Lookup-Tabelle (arm64e, 32 Einträge, Auszug):**

| deviceState | startingState | Stufe |
|-------------|---------------|-------|
| 0 | 0 | **[OK]** |
| 1 | 1 | **[OK]** |
| 2 | 2 | **[OK]** |
| 3 | 3 | **[OK]** |
| 4 | 4 | **[OK]** |
| 5 | 5 | **[OK]** |
| 6 | 1 | **[OK]** |
| 7 | 0 | **[OK]** |
| 8–31 | 0 | **[OK]** |

→ Für die **häufigsten Modi 0–5** ist das Mapping **identisch** (StartingState = DeviceState). Abweichungen nur bei **6** und **7**.

---

### 2.3 Human-readable Starting-State-Namen (Log)

| Index | String in MobileDevice | Vermuteter Modus | Stufe |
|-------|------------------------|------------------|-------|
| 0 | `Recovery` | Recovery-Mode-Proxy | **[~]** |
| 1 | `Restore OS` | RestoreMode / post-iBEC | **[~]** |
| 2 | `Ramrod OS` | Ramrod-Proxy | **[~]** |
| 3 | `Booted OS` | BootedOS (Lockdown) | **[OK]** + Enum-String `kAMRestorableDeviceStateBootedOS` |
| 4 | `Port DFU` | Port-DFU-Proxy | **[~]** |
| 5 | `Unknown` | unbekannt / Fehler | **[~]** |

Log-Format: `Starting State: ` + Name; dazu `ECID:0x%llX DeviceState:%d` **[OK]** strings.

**AudioAccessory5,1 aus BootedOS:** Trace `handleRestorableDeviceEvent: ATTACHED BootedOS AudioAccessory` → DeviceState **BootedOS** → StartingState **3 (Booted OS)** **[~]** (Index 3 aus Tabelle + Log-Reihenfolge; kein Restore-Lauf zur Log-Zeile „Starting State:“).

---

### 2.4 Standard-State-Machine-Schritte (MobileRestore)

| SM-Schritt (String) | Bedeutung | Stufe |
|---------------------|-----------|-------|
| `Preparing For Device Recovery` | Recovery-Vorbereitung (EnterRecovery / Recovery-Reboot) | **[OK]** |
| `Preparing For Restore OS` | RestoreMode/Ramdisk-Phase | **[OK]** |
| `Performing Restore` | eigentlicher Flash | **[OK]** |

**Nicht startbar aus:**

| Modus | String | Stufe |
|-------|--------|-------|
| RestoreMode | `Can't start a restore from restoreOS.` | **[OK]** |
| RamrodOS | `Can't start a restore from ramrodOS.` | **[OK]** |

---

### 2.5 Eingaben — was StartingState **beeinflusst** vs. **nicht**

#### A) Aktueller Device Mode — **primär**

| Fund | Binary | Bedingung | Resultierender Start | Stufe |
|------|--------|-----------|----------------------|-------|
| Proxy-Feld +0x34 | MobileDevice | BootedOS-Attach | StartingState **3** | **[OK]** Disassembly |
| `Can't restore device in this state - please reboot into Recovery or DFU` | MobileDevice | Restore auf **ungültigem** DeviceState | **Abbruch** vor SM | **[OK]** |
| `Failed to get state for device` | MobileDevice | State nicht lesbar | SM-Erstellung fehl | **[OK]** |
| `Can't create state machine with unknown starting state: %d` | MobileDevice | StartingState ∉ {0..5} | SM-Erstellung fehl | **[OK]** |

#### B) ProductTypeID `0x22008006` — **nicht** für StartingState

| Fund | Ort | Rolle | Stufe |
|------|-----|-------|-------|
| `SupportedProductTypeIDs.DFU/Recovery = 570458118` | IPSW `Restore.plist` | AuthInstall/IPSW-Match **DFU vs Recovery** | **[OK]** |
| `Restorable product type ID is 0x%x` | AMPDevicesAgent | Logging/Matching | **[OK]** |
| `_AMRestorableDeviceGetStartingState` | MobileDevice | liest **nur** +0x34, **kein** ProductTypeID-String | **[OK]** otool |

→ **`0x22008006` ist keine USB-PID** und **kein StartingState-Input**.

#### C) RestoreBehavior Erase / Upgrade — **Identity, nicht Startmodus**

| Fund | Binary | Bedingung | Wirkung | Stufe |
|------|--------|-----------|---------|-------|
| `AuthInstallRestoreBehavior` | MobileDevice, AMPDevicesAgent | Option gesetzt | `Found AuthInstallRestoreBehavior and selecting behavior based on that.` | **[OK]** |
| `RestoreBehavior: Erase` / `Upgrade` | IPSW BuildManifest | Identity-Auswahl | Customer Erase vs Upgrade Install | **[OK]** |
| `eraseInstall` | MobileDevice | Option-Key | Erase-Pfad in AuthInstall | **[OK]** |
| StartingState-Lookup | MobileDevice | — | **kein** Bezug zu Erase/Upgrade | **[OK]** |

#### D) RecoveryVariant — **Sidecar-Identity**

| Fund | Ort | Wirkung | Stufe |
|------|-----|---------|-------|
| `Info.RecoveryVariant` | IPSW, MobileDevice | Verknüpft Erase/Upgrade → „Recovery Customer Install“ | **[OK]** |
| `AMAuthInstallSetRecoveryOSVariant` | MobileDevice | setzt Recovery-OS-Variante in Restore-Options | **[OK]** |
| `Restore Behavior specified - skipping recovery variant` | MobileDevice | kein Recovery-OS-Sidecar | **[OK]** |
| StartingState | MobileDevice | **kein** RecoveryVariant-String in GetStartingState-Pfad | **[OK]** |

#### E) Restore-Optionen mit SM-Einfluss (nicht StartingState-Enum)

| Option | String | Wirkung | Stufe |
|--------|--------|---------|-------|
| **`forceDFU`** | `forceDFU` (direkt vor „Can't restore device in this state…“) | Erzwingt **DFU-Pfad** in Restore-Entry **[~]** | **[OK]** String-Kontext |
| `OverrideFinishStage` | `kAMRestorableRestoreOptionOverrideFinishStage` | überschreibt **End-Schritt** der SM, nicht Start | **[OK]** |
| `RestoreStateInfo` (Array) | `Failed to create custom state machine from RestoreStateInfo array` | **Custom-SM** statt Standard | **[OK]** |
| `InitialStateIsDFU` | neben Attestation-Strings | nur **`Not requesting attestation for restore not started from DFU`** | **[OK]** — Attestation, nicht Pfadwahl |

---

### 2.6 DFU-Zweig: zwingend, optional, oder nur bei bereits sichtbarem DFU?

| Evidenz | Interpretation | Stufe |
|---------|----------------|-------|
| AMPDevicesAgent: erster SM-State `kRestoringWaitingForDFUToSecondDFURestore` | UI-SM **plant** DFU-Warte-Phasen | **[OK]** strings |
| `mPreemptiveRestorableDeviceRef != nullptr` && DFU/Recovery/Restore preemptive **null** | typischer **BootedOS-Start** (Restorable, nicht schon DFU) | **[OK]** |
| MobileDevice: StartingState aus **aktuell sichtbarem** Proxy-Typ | Gerät **schon in DFU** → anderer StartingState (DeviceState **1** oder **6**) | **[~]** |
| `forceDFU` Restore-Option | Host kann DFU **erzwingen**, auch von BootedOS | **[OK]** |
| `Entering recovery mode` / `Failed to put booted OS device into recoverymode` | alternativer **aktiver** Einstieg BootedOS→Recovery | **[OK]** |
| `AMDeviceEnterRecovery` importiert in AMPDevicesAgent | aktiver Recovery-Einstieg im Finder-Pfad | **[OK]** nm |
| `PutIntoDFU` **nicht** in AMPDevicesAgent | kein direktes Agent-Poking in DFU | **[OK]** |
| IPSW enthält `Firmware/dfu/iBSS|iBEC.b520…` + `SupportedProductTypeIDs.DFU` | DFU-**Payload** vorhanden, unabhängig davon ob User manuell in DFU geht | **[OK]** |

**Fazit DFU-Zweig:**

1. **Nicht global zwingend** für jedes Gerät — `forceDFU` wäre überflüssig, wenn immer DFU nötig wäre. **[~]**
2. **Standard-BootedOS-Restore:** MobileRestore startet mit **Booted OS (3)**; Standard-SM beginnt mit **`Preparing For Device Recovery`** → aktiver Recovery-Einstieg, **danach** ggf. DFU/RestoreMode über SM-Schritte und AMP-`kRestoringWaitingFor*DFU*`. **[~]**
3. **Bereits in DFU:** StartingState folgt **sichtbarem DFU-Proxy** (DeviceState≠BootedOS); kein manuelles DFU nötig. **[~]**
4. **Runtime für AudioAccessory5,1:** nicht beobachtet (kein Restore-Lauf). **[OK]** Trace-Negativ

---

### 2.7 Fund-Tabelle StartingState (vollständig)

| # | Datei / Binary | Symbol / String | Entscheidungsbedingung | Resultierender State | Stufe |
|---|----------------|-----------------|------------------------|----------------------|-------|
| S1 | MobileDevice | `_AMRestorableDeviceGetStartingState` | `deviceState` @ +0x34 | `table[deviceState]` | **[OK]** |
| S2 | MobileDevice | `Starting State:` + Namen 0–5 | Log nach SM-Create | Human-readable Mode | **[OK]** |
| S3 | MobileDevice | `Failed to create standard state machine` | Standard-Pfad | SM mit 3 Hauptschritten | **[OK]** |
| S4 | MobileDevice | `Preparing For Device Recovery` | erster Standard-Schritt ab BootedOS | Recovery-Vorbereitung | **[~]** |
| S5 | MobileDevice | `forceDFU` | Restore-Option true | DFU-Pfad erzwungen | **[~]** |
| S6 | MobileDevice | `Can't restore device in this state…` | ungültiger Mode | **Abbruch** | **[OK]** |
| S7 | MobileDevice | `AuthInstallRestoreBehavior` | vor Restore | Identity Erase/Upgrade | **[OK]** |
| S8 | IPSW | `RecoveryVariant` | BuildIdentity | Recovery-OS-Sidecar | **[OK]** |
| S9 | AMPDevicesAgent | `kRestoringWaitingForDFUToSecondDFURestore` | MobileRestore-SM Start | Warte/DFU-Phase (UI) | **[OK]** |
| S10 | AMPDevicesAgent | `_AMRestorableDeviceGetState` (import) | Agent prüft Mode | kein StartingState-Aufruf | **[OK]** |
| S11 | Trace | `ATTACHED BootedOS AudioAccessory` | <REDACTED_NAME> normal | DeviceState BootedOS → Start **3** | **[~]** |

---

## 3. Priorität 2 — USB-Kennungen

### 3.1 Klassifikationsschema

| Klasse | Bedeutung |
|--------|-----------|
| **H-A** | **HomePod mini (AudioAccessory5,1) belegt** — Trace, ioreg, ProductType-Korrelation |
| **H-F** | **HomePod-Familie** (AudioAccessory / iOS-Device-USB) — Treiber-Match, nicht modus-spezifisch |
| **G-D** | **Generische Apple-DFU-Discovery** — Host pollt viele PIDs, **kein** AudioAccessory-Bezug |
| **G-R** | **Generische Apple-Recovery** — irecovery/Recovery-Stack, **kein** HomePod-Nachweis |
| **M** | **Manifest-ID** — kein USB |

---

### 3.2 BootedOS-USB-Baseline — AudioAccessory5,1 (lokal bestätigt)

**Quelle:** lokaler **ioreg**- / **lsusb**- / **devicectl**-Output (Gerät <REDACTED_NAME>, Normalbetrieb, Jul 2026).  
**Zweck:** Referenz-Deskriptor für spätere Vergleiche nach Recovery-/DFU-Übergang.  
**Stufe:** alle Felder unten **`[OK]`**, sofern nicht anders markiert.

#### 3.2.1 Gerät und Host-Sicht

| Feld | Wert | Stufe |
|------|------|-------|
| Modell (Marketing) | HomePod mini | **[OK]** |
| ProductType | `AudioAccessory5,1` | **[OK]** |
| CoreDevice State | `available (paired)` | **[OK]** devicectl |
| ECID (dezimal) | `<REDACTED_DEVICE_ID>` | **[OK]** |
| ECID (hex) | `<REDACTED_DEVICE_ID>` | **[OK]** |
| Location ID | `0x01100000` | **[OK]** ioreg |
| Seriennummer | lokal erfasst (ioreg); **nicht** in öffentlicher Dokumentation | **[OK]** intern |

#### 3.2.2 USB-Deskriptor (BootedOS)

| Feld | Wert | Stufe |
|------|------|-------|
| USB VID | `0x05AC` (Apple Inc.) | **[OK]** |
| USB PID | `0x12B0` (4784 dezimal) | **[OK]** |
| USB Product String | `HomePod` | **[OK]** |
| USB bcdDevice | `0x0501` / **5.01** | **[OK]** |
| USB-Version (Deskriptor) | **2.10** (USB 2.0) | **[OK]** |
| Geschwindigkeit | **High Speed** / **480 Mbps** | **[OK]** |
| Konfiguration | **Apple Mobile Device (AMDevice)** + **NCM** (Network Control Model) | **[OK]** |

#### 3.2.3 USB-Interfaces (BootedOS)

| # | Interface / Dienst | Rolle | Stufe |
|---|-------------------|-------|-------|
| 1 | **Apple USB Multiplexor** | usbmuxd / Lockdown-Transport (`com.apple.mobile.lockdown`) | **[OK]** |
| 2 | **NCM Control** | Netzwerk-Control-Plane (RSD/Remote-Service-Vorbereitung) | **[OK]** |
| 3 | **NCM Data** | Netzwerk-Daten-Plane | **[OK]** |
| 4 | **NCM Control** (zweite Instanz) | zweites NCM-Control-Interface | **[OK]** |
| 5 | **NCM Data** (zweite Instanz) | zweites NCM-Data-Interface | **[OK]** |

#### 3.2.4 Bewertung

Die Kombination **Apple USB Multiplexor + NCM (Control/Data, zweimal)** ist der erwartete **BootedOS-Normalbetrieb** für ein gepairtes Apple-Gerät mit Lockdown und CoreDevice/RSD-Pfad:

- **usbmux**-Interface → MobileDevice/AMPDeviceDiscovery, Restorable-Attach `BootedOS`, Lockdown-Session.
- **NCM**-Interfaces → Netzwerk-Tunnel für Remote Service Discovery / CoreDevice (`available (paired)`).

Damit ist dieser Deskriptor die **Vergleichsbasis** für Recovery-/DFU-Enumeration: Abweichungen (fehlendes NCM, anderer PID, kein Multiplexor, Recovery-Bulk/Serial statt Multiplexor) signalieren einen Mode-Wechsel.

---

### 3.2b Recovery-USB-Baseline — AudioAccessory5,1 (lokal bestätigt)

**Quelle:** USB-Deskriptor nach kontrolliertem `AMDeviceEnterRecovery` (ein Request, kein Restore, kein DFU); Gerät <REDACTED_NAME> / HomePod mini, Jul 2026.  
**Auslöser:** genau ein `AMDeviceEnterRecovery` / Lockdown `EnterRecovery` — siehe `docs/HOMEPOD_MINI_RECOVERY_CONFIRMED.md`.  
**Stufe:** alle Felder unten **`[OK]`**, sofern nicht anders markiert.

#### 3.2b.1 Gerät und Host-Sicht

| Feld | Wert | Stufe |
|------|------|-------|
| Modell (Marketing) | HomePod mini | **[OK]** |
| ProductType | `AudioAccessory5,1` | **[OK]** |
| CoreDevice State | **`unavailable`** | **[OK]** |
| ECID (hex) | `<REDACTED_DEVICE_ID>` — **identisch zu BootedOS** | **[OK]** |
| Übergang | BootedOS `0x12B0` → Recovery `0x1281` | **[OK]** |
| Auslöser | genau ein `AMDeviceEnterRecovery`-Request | **[OK]** |
| Kein Auto-Restore / kein DFU | kein `AMRestorePerform*`, kein `AMDFUModeDevice` | **[OK]** |

#### 3.2b.2 USB-Deskriptor (Recovery)

| Feld | Wert | Stufe |
|------|------|-------|
| USB VID | `0x05AC` (Apple Inc.) | **[OK]** |
| USB PID | **`0x1281`** (4737 dezimal) | **[OK]** |
| USB Product String | **`Apple Mobile Device (Recovery Mode)`** | **[OK]** |
| USB bcdDevice | **`0x0000`** | **[OK]** |
| USB-Version (Deskriptor) | **2.00** (USB 2.0) | **[OK]** |
| Geschwindigkeit | **High Speed** / **480 Mbps** | **[OK]** |
| Konfiguration | **Apple Mobile Device (Recovery Mode)** | **[OK]** |
| CPID im Serial Descriptor | **`0x8006`** | **[OK]** |

#### 3.2b.3 USB-Interfaces (Recovery)

| # | Interface | Rolle | Stufe |
|---|-----------|-------|-------|
| 1 | **Recovery Bulk OUT** | Recovery-Flash-/Befehlskanal | **[OK]** |
| 2 | **Apple USB Serial Interface** (Bulk IN/OUT) | serieller Recovery-Kanal | **[OK]** |

**Abwesenheiten (gegen BootedOS):**

| Merkmal | BootedOS | Recovery | Stufe |
|---------|----------|----------|-------|
| USB Multiplexor | **ja** | **nein** | **[OK]** |
| NCM Control/Data | **ja, zweimal** | **nein** | **[OK]** |

#### 3.2b.4 Bewertung

Recovery am HomePod mini ist durch **PID `0x1281`**, Product **`Apple Mobile Device (Recovery Mode)`**, **Recovery Bulk OUT + Apple USB Serial**, **fehlendes NCM/Multiplexor** und **CoreDevice `unavailable`** eindeutig von BootedOS (`0x12B0`, `HomePod`, Multiplexor+NCM, `available (paired)`) unterscheidbar.

---

### 3.3 HomePod mini — belegte Kennungen (konsolidiert)

Vollständige USB-Deskriptoren: BootedOS **§3.2**, Recovery **§3.2b**. Modus-Übersicht:

| Modus | VID:PID | Stufe |
|-------|---------|-------|
| **BootedOS** | `0x05AC:0x12B0` | **[OK]** |
| **Recovery** | `0x05AC:0x1281` | **[OK]** |
| **RestoreOS** | `0x05AC:0x12AC` | **[OK]** (Trace `recovery_trace_20260711_142207`) |
| **DFU** | — | **[?]** |

Tabelle unten fasst Trace-, IPSW- und Host-Framework-Korrelationen zusammen.

| Kennung | Wert | Modus | Quelle | Klasse | Stufe |
|---------|------|-------|--------|--------|-------|
| USB VID | `0x05ac` | alle | Trace, ioreg | H-A | **[OK]** |
| USB PID Normal | **`0x12b0`** (4784) | **BootedOS** | Trace, ioreg, DFU-Sweep, TheAppleWiki | H-A | **[OK]** |
| USB PID Recovery | **`0x1281`** (4737) | **Recovery** | EnterRecovery-Lauf, USB-Deskriptor | H-A | **[OK]** |
| USB PID RestoreOS | **`0x12ac`** (4780) | **RestoreOS** | Trace 142207 | H-A | **[OK]** |
| USB Product String | `HomePod` | BootedOS | ioreg, Trace | H-A | **[OK]** |
| USB Product String | `Apple Mobile Device (Recovery Mode)` | Recovery | USB-Deskriptor | H-A | **[OK]** |
| Device registration class | **`0x20`** | BootedOS Restorable | Trace (`Found a device with a known device registration class: 0x20`) | H-A | **[OK]** |
| Restorable-Event | `ATTACHED BootedOS AudioAccessory` | BootedOS | Trace | H-A | **[OK]** |
| usbmux product ID | `0x12b0` | BootedOS | Trace `kAMDeviceAttached` | H-A | **[OK]** |
| ProductType | `AudioAccessory5,1` | BootedOS | Trace, remotectl, DeviceMap | H-A | **[OK]** |
| ProductTypeID (Host/IPSW) | **`0x22008006`** (570458118) | DFU+Recovery **Listen** | `Restore.plist` | **M** (nicht USB) | **[OK]** |
| Board/Chip | BDID `0x22`, CPID `0x8006` | — | IPSW, DeviceMap | H-A | **[OK]** |

**Kernel-Treiber `AppleUSBHostiOSDevice`:**

| Feld | Wert | Klasse | Stufe |
|------|------|--------|-------|
| `idVendor` | 1452 (`0x05ac`) | H-F | **[OK]** ioreg |
| `idProductArray` | **4752, 4768, 4784** → **`0x1290`, `0x12a0`, `0x12b0`** | H-F | **[OK]** ioreg |
| `idProductMask` | `65520` (`0xfff0`) | H-F | **[~]** — Match-Familie, nicht Einzel-PID |

→ **`0x12b0` ist der einzige PID mit direktem HomePod-mini-Nachweis.**  
→ **`0x1290` / `0x12a0`** sind **dieselbe iOS-Device-USB-Familie**, aber **nicht** AudioAccessory5,1-spezifisch belegt (evtl. andere HomePod-/Accessory-Generationen). **[~]**

---

### 3.4 Generische Apple-DFU-Discovery (G-D)

**Quelle:** `homepod_trace_20260711_124904` — `Starting Device Discovery for DFU devices with VID 0x5ac PID 0x…`  
**Mechanismus:** MobileDevice `taDFU_deviceinterfaced_startDeviceDiscoveryForVIDPID` — **passives Lauschen**, kein Mode-Wechsel.

| PID | Dez | AudioAccessory-Bezug | Klasse |
|-----|-----|----------------------|--------|
| `0x1220` | 4640 | **Nein** | G-D |
| `0x1221` | 4641 | **Nein** | G-D |
| `0x1222` | 4642 | **Nein** | G-D |
| `0x1223` | 4643 | **Nein** | G-D |
| `0x1224` | 4644 | **Nein** | G-D |
| `0x1225` | 4645 | **Nein** | G-D |
| `0x1226` | 4646 | **Nein** | G-D |
| `0x1227` | 4647 | **Nein** | G-D |
| `0x1228` | 4648 | **Nein** | G-D |
| `0x1229` | 4649 | **Nein** | G-D |
| `0x1231` | 4657 | **Nein** | G-D |
| `0x1232` | 4658 | **Nein** | G-D |
| `0x1233` | 4659 | **Nein** | G-D |
| `0x1234` | 4660 | **Nein** | G-D |
| `0x1240` | 4672 | **Nein** | G-D |
| `0x1241` | 4673 | **Nein** | G-D |
| `0x1242` | 4674 | **Nein** | G-D |
| `0x1243` | 4675 | **Nein** | G-D |
| `0x1245` | 4677 | **Nein** | G-D |
| `0x1246` | 4678 | **Nein** | G-D |
| `0x1247` | 4679 | **Nein** | G-D |
| `0x1248` | 4680 | **Nein** | G-D |
| `0x1249` | 4681 | **Nein** | G-D |
| `0x124a` | 4682 | **Nein** | G-D |
| `0x1250` | 4688 | **Nein** | G-D |
| `0x1280` | 4736 | **Nein** | G-D |
| `0x1281` | 4737 | **Ja** — **Recovery** `AudioAccessory5,1` **[OK]** (nicht DFU) | G-D / H-A |
| `0x168a` | 5770 | **Nein** | G-D |

**Wichtig:** Während <REDACTED_NAME> verbunden war, blieb sichtbar **`0x12b0`** — **keine** DFU-PID aus dieser Liste. **[OK]** Trace + DFU-Hulk-Sweep

**MobileDevice-Strings:** PIDs werden **nicht** als ASCII-Literale in MobileDevice/DiscoveryAgent gespeichert; Discovery loggt **`VID 0x%x PID 0x%x`** dynamisch. **[OK]**

---

### 3.5 Generische Recovery / irecovery (G-R)

| Beobachtung | Quelle | HomePod mini? | Stufe |
|-------------|--------|---------------|-------|
| `irecovery -m/-q` → `Unable to connect` | pid_12b0_map, DFU-Sweep | **Nein** bei BootedOS-USB `0x12B0` | **[OK]** |
| Kein Recovery-USB-PID in IPSW | `Restore.plist` | **Nein** — nur ProductTypeID-Listen | **[OK]** |
| `Recovery mode device connected with ECID` | MobileDevice-String | generisch; EnterRecovery-Lauf bestätigt Moduswechsel | **[OK]** |
| Recovery-USB-PID **`0x1281`** | EnterRecovery-Lauf + USB-Deskriptor | **Ja** — `Apple Mobile Device (Recovery Mode)` | **[OK]** |

→ **Recovery-USB-PID für HomePod mini (`AudioAccessory5,1`): `0x1281`.** DFU-PID weiterhin **[?]**.

---

### 3.6 IPSW / Manifest — USB vs. ProductTypeID

| Key | Wert | USB? | Stufe |
|-----|------|------|-------|
| `SupportedProductTypeIDs.DFU` | `[570458118]` | **Nein** | **[OK]** |
| `SupportedProductTypeIDs.Recovery` | `[570458118]` | **Nein** | **[OK]** |
| `Firmware/dfu/iBSS.b520.RELEASE.im4p` | vorhanden | DFU-**Payload**, kein PID | **[OK]** |
| `ApInRomDFU` (Rules) | in BuildManifest | DFU-**Regel**, kein PID | **[OK]** |

Packung: `0x22008006 = (BDID << 24) | CPID = (0x22 << 24) | 0x8006` **[OK]** konsistent mit IPSW.

---

### 3.7 Negativbefunde (HomePod DFU/Recovery USB)

| Test | Ergebnis | Stufe |
|------|----------|-------|
| DFU-Hulk-Sweep (8 Tests, Jul 2026) | durchgängig **`pid=0x12b0`**, irecovery fail | **[OK]** |
| Host-Support-Trace (Jul 2026) | kein PID-Wechsel, kein DFU/Recovery-Attach | **[OK]** |
| TheAppleWiki USB-PIDs | `0x12b0` = HomePod; **kein** HomePod-DFU-Eintrag | **[~]** extern |

---

### 3.8 Modus-Vergleich — BootedOS vs. Recovery vs. RestoreOS vs. DFU

Referenz: BootedOS **§3.2**, Recovery **§3.2b**, RestoreOS Trace `recovery_trace_20260711_142207`. DFU-Spalte bleibt **`[?]`**.

| Modus | VID:PID | Stufe |
|-------|---------|-------|
| BootedOS | `0x05AC:0x12B0` | **[OK]** |
| Recovery | `0x05AC:0x1281` | **[OK]** |
| RestoreOS | `0x05AC:0x12AC` | **[OK]** |
| DFU | — | **[?]** |

| Merkmal | BootedOS | Recovery | RestoreOS | DFU |
|---------|----------|----------|-----------|-----|
| **Modell / ProductType** | HomePod mini / `AudioAccessory5,1` **[OK]** | `AudioAccessory5,1` **[OK]** | `AudioAccessory5,1` **[OK]** Trace | `[?]` |
| **CoreDevice State** | `available (paired)` **[OK]** | **`unavailable`** **[OK]** | `[?]` | `[?]` |
| **USB VID** | `0x05AC` **[OK]** | `0x05AC` **[OK]** | `0x05AC` **[OK]** | `[?]` |
| **USB PID** | **`0x12B0`** **[OK]** | **`0x1281`** **[OK]** | **`0x12AC`** **[OK]** | `[?]` |
| **USB Product String** | `HomePod` **[OK]** | `Apple Mobile Device (Recovery Mode)` **[OK]** | `HomePod` **[OK]** Trace | `[?]` |
| **USB bcdDevice** | `0x0501` / 5.01 **[OK]** | **`0x0000`** **[OK]** | `[?]` | `[?]` |
| **USB-Version** | 2.10 **[OK]** | **2.00** **[OK]** | `[?]` | `[?]` |
| **Geschwindigkeit** | High Speed / 480 Mbps **[OK]** | High Speed / 480 Mbps **[OK]** | `[?]` | `[?]` |
| **Konfiguration** | Apple Mobile Device + NCM **[OK]** | Apple Mobile Device (Recovery Mode) **[OK]** | `[?]` | `[?]` |
| **Interface: USB Multiplexor** | **ja** **[OK]** | **nein** **[OK]** | `[?]` | `[?]` |
| **Interface: NCM Control/Data** | **ja, zweimal** **[OK]** | **nein** **[OK]** | `[?]` | `[?]` |
| **Interface: Recovery Bulk OUT** | nein | **ja** **[OK]** | `[?]` | `[?]` |
| **Interface: Apple USB Serial (Bulk IN/OUT)** | nein | **ja** **[OK]** | `[?]` | `[?]` |
| **ECID (hex)** | `<REDACTED_DEVICE_ID>` **[OK]** | **identisch** **[OK]** | identisch **[OK]** Trace | `[?]` |
| **CPID (Serial Descriptor)** | — | **`0x8006`** **[OK]** | `[?]` | `[?]` |
| **Location ID** | `0x01100000` **[OK]** | wechselt bei Re-Enumeration **[~]** | `[?]` | `[?]` |
| **ProductTypeID (IPSW, kein USB)** | — | `0x22008006` **[OK]** | `0x22008006` **[OK]** | `0x22008006` **[OK]** |
| **Device registration class** | `0x20` **[OK]** Trace | `[?]` | `[?]` | `[?]` |
| **StartingState (MobileDevice)** | **3** „Booted OS“ **[~]** | **0** Recovery **[~]** | `[?]` | **~1 / 6** DFU/Port-DFU **[~]** |
| **Restorable-Event (Host)** | `ATTACHED BootedOS AudioAccessory` **[OK]** | `Recovery mode device connected…` **[OK]** | `RestoreOS mode device connected` **[OK]** Trace | DFU-Attach **[?]** |
| **irecovery / IRecovery** | `Unable to connect` **[OK]** | `[?]` | `[?]` | `[?]` |
| **AudioAccessory5,1-spezifisch belegt** | **[OK]** | **[OK]** | **[OK]** | **[?]** |
| **Aktiver Einstieg (beobachtet)** | — | `AMDeviceEnterRecovery` (1×) **[OK]** | Finder-Restore **[OK]** | nicht beobachtet **[OK]** |

**Kurz:** BootedOS = **`0x12B0` + Multiplexor + NCM**. Recovery = **`0x1281` + Recovery Bulk + USB Serial, kein NCM/Mux**. RestoreOS = **`0x12AC`** (Ramdisk/Flash). DFU-PID offen.

---

## 4. Schichten-Zusammenspiel (BootedOS-Restore, rekonstruiert)

```
User startet Restore (Finder)
        │
        ▼
AuthInstallRestoreBehavior → Erase | Upgrade  (+ RecoveryVariant Metadaten)     [I]
        │
        ▼
AMRestorableDeviceRestore
        ├─ deviceState @+0x34  (BootedOS = 3)
        ├─ GetStartingState → 3 „Booted OS“
        ├─ optional: forceDFU → DFU-Pfad                                     [~]
        └─ Standard-SM: Preparing For Device Recovery → … → Performing Restore
        │
        ▼
AMPDevicesAgent MobileRestore-SM (parallel/overlays)
        ├─ kRestoringWaitingForDFU* (Warte Re-Enumeration)
        ├─ AMDeviceEnterRecovery / Recovery Reboot (aktiv)                     [A]
        └─ AMRestorePerform* nach Mode-Appearance                              [A]
        │
        ▼
USB sichtbar: 0x12b0 (BootedOS) → 0x1281 (Recovery) → 0x12ac (RestoreOS) → 0x12b0; DFU-PID [?]
```

---

## 5. Offene Punkte (explizit)

| ID | Punkt | Stufe |
|----|-------|-------|
| U1 | Exakte **deviceState-Enum-Namen** 0–7 (nur BootedOS als String `kAMRestorableDeviceStateBootedOS`) | **[?]** |
| U2 | **HomePod DFU-USB-PID** | **[?]** |
| U3 | **HomePod Recovery-USB-PID** | **`0x1281`** **[OK]** EnterRecovery-Lauf; DFU-PID **[?]** |
| U4 | Runtime-Log **`Starting State: Booted OS`** bei AudioAccessory5,1 | **[?]** (kein Restore) |
| U5 | Ob AMP-SM für HomePod **immer** `kRestoringWaitingForDFU*` durchläuft oder Recovery-Shortcut nutzt | **[?]** |
| U6 | Inhalt **`mobileDeviceModesDictionary`** / **`mobileDeviceProductTypesForModeDictionary`** (nur Null-Checks in Strings) | **[?]** |

---

## 6. Quellen

| Pfad | Inhalt |
|------|--------|
| `docs/RESTORE_ORCHESTRATOR_DECISION_ANALYSIS.md` | Orchestrator-Basis |
| `exports/tmp_MobileDevice_arm64e.dylib` | Lookup-Tabelle @ 0x3145bc |
| `exports/ipsw_AudioAccessory5,1_23L471/plists/Restore.plist` | ProductTypeIDs |
| `exports/homepod_pid_12b0_map_latest.txt` | ioreg 0x12b0 |
| `docs/pid_12b0_architecture.md` | AppleUSBHostiOSDevice 0x1290/12a0/12b0, Interface-Topologie |
| Lokaler ioreg / lsusb / devicectl (Jul 2026) | BootedOS-Baseline §3.2, Recovery-Baseline §3.2b |
| `docs/HOMEPOD_MINI_RECOVERY_CONFIRMED.md` | EnterRecovery-Lauf + Recovery-USB-Baseline |
| `exports/homepod_dfu_hulk_sweep/` | PID-Negativbefunde |
| `~/Desktop/homepod_trace_20260711_124904/` | DFU-Discovery-PID-Liste |

---

## 7. Methodische Grenzen

- Keine Live-Restore-Traces → StartingState-**Log-Zeile** und DFU-Pfadtiefe unbelegt.
- Enum-Namen 0–2, 4–7 aus **Disassembly + String-Reihenfolge** inferiert, nicht aus Headern.
- Generische DFU-PIDs **bewusst nicht** als HomePod-PIDs ausgegeben (Anforderung).
