# HomePod mini — Recovery bestätigt (Laufzeittest)

**Zweck:** Zusammenfassung **ausschließlich bestätigter** Ergebnisse aus dem kontrollierten `AMDeviceEnterRecovery`-Lauf und den zugehörigen Recovery-Traces.  
**Methode:** keine neuen Tests; nur Auswertung vorhandener Artefakte.  
**Vertrauensstufen:** **[OK]** belegt · **[~]** wahrscheinlich · **[?]** offen

---

## 1. Gerät

| Feld | Wert | Status |
|------|------|--------|
| Produkt | HomePod mini | **[OK]** |
| ProductType | `AudioAccessory5,1` | **[OK]** |
| HardwareModel / BoardConfig | `B520AP` / `b520ap` | **[OK]** |
| CPID | `0x8006` (Lockdown `ChipID` = 32774) | **[OK]** |
| BDID | `0x22` (Lockdown `BoardId` = 34) | **[OK]** |
| BootedOS USB-PID | `0x12B0` (`0x05AC:0x12B0`) | **[OK]** |
| Recovery USB-PID | `0x1281` (`0x05AC:0x1281`) | **[OK]** |
| UDID | `<REDACTED_DEVICE_ID>` | **[OK]** |
| ECID | `<REDACTED_DEVICE_ID>` | **[OK]** |

**Beweisquellen:** `exports/enter_recovery_runtime_20260711_151635/phase1_preflight.txt`, `phase2_enter_recovery.txt`; `exports/recovery_trace_20260711_151636/before/`; `docs/STARTING_STATE_AND_USB_IDS.md` §3.2, §3.2b.

### Modus-Übersicht (USB)

| Modus | VID:PID | Stufe |
|-------|---------|-------|
| BootedOS | `0x05AC:0x12B0` | **[OK]** |
| Recovery | `0x05AC:0x1281` | **[OK]** |
| RestoreOS | `0x05AC:0x12AC` | **[OK]** (Trace `recovery_trace_20260711_142207`) |
| DFU | — | **[?]** |

---

## 1b. Recovery-USB-Baseline (nach EnterRecovery)

**Auslöser:** genau ein `AMDeviceEnterRecovery`-Request; kein Restore automatisch gestartet; kein DFU beobachtet.

### USB-Deskriptor

| Feld | Wert | Status |
|------|------|--------|
| USB VID | `0x05AC` | **[OK]** |
| USB PID | `0x1281` | **[OK]** |
| USB Product String | `Apple Mobile Device (Recovery Mode)` | **[OK]** |
| USB-Version | **2.00** | **[OK]** |
| Geschwindigkeit | High Speed / 480 Mbps | **[OK]** |
| bcdDevice | `0x0000` | **[OK]** |
| Konfiguration | Apple Mobile Device (Recovery Mode) | **[OK]** |

### Interfaces

| Interface | Status |
|-----------|--------|
| Recovery Bulk OUT | **[OK]** |
| Apple USB Serial Interface (Bulk IN/OUT) | **[OK]** |
| USB Multiplexor | **nein** **[OK]** |
| NCM Control/Data | **nein** **[OK]** |

### Host- und Identitäts-Korrelation

| Feld | Wert | Status |
|------|------|--------|
| CoreDevice State | `unavailable` | **[OK]** |
| ECID | identisch zu BootedOS (`<REDACTED_DEVICE_ID>`) | **[OK]** |
| CPID im Serial Descriptor | `0x8006` | **[OK]** |
| Übergang | BootedOS `0x12B0` → Recovery `0x1281` | **[OK]** |

**Quelle:** `docs/STARTING_STATE_AND_USB_IDS.md` §3.2b; EnterRecovery-Lauf `exports/enter_recovery_runtime_20260711_151635/`.

---

## 2. Laufzeittest — `AMDeviceEnterRecovery`

### Zeitfenster

| Phase | UTC | Lokale Zeit (UTC+2) |
|-------|-----|---------------------|
| Phase 1 (Preflight + Trace-Start) | 2026-07-11 15:16:35 – 15:16:58 | 17:16 |
| Phase 2 (`--send-only`, ein Request) | 2026-07-11 16:55:47 – 16:57:50 | 18:55 – 18:57 |

### Werkzeuge

| Komponente | Pfad |
|------------|------|
| Probe-Tool | `tools/enter_recovery_once.c` |
| Orchestrator | `scripts/homepod_enter_recovery_runtime_test.sh` |
| Beobachtungs-Trace | `scripts/homepod_recovery_trace.sh` (parallel, read-only) |

### Lockdown-/API-Ergebnis (Phase 2)

| Prüfpunkt | Ergebnis | Status |
|-----------|----------|--------|
| `AMDeviceConnect` | `0x00000000` → `kAMDSuccess` | **[OK]** |
| `AMDeviceStartSession` | `0x00000000` → `kAMDSuccess` | **[OK]** |
| `AMDeviceEnterRecovery` | `0x00000000` → `kAMDSuccess` | **[OK]** |
| `ENTER_RECOVERY_SENT` | `yes` | **[OK]** |
| `ENTER_RECOVERY_RC` | `0x00000000` | **[OK]** |
| `ENTER_RECOVERY_NAME` | `kAMDSuccess` | **[OK]** |
| Genau ein Request | ein `SENDING AMDeviceEnterRecovery` in `phase2_enter_recovery.txt` | **[OK]** |
| Keine weiteren Befehle | Orchestrator: 120 s Beobachtung, danach Stopp; kein zweiter API-Call | **[OK]** |
| Kein DFU | Tool enthält kein `PutIntoDFU` / `AMRestorePerformDFURestore` | **[OK]** |
| Kein Firmware-Upload | kein `AMRestorePerform`, kein IPSW, keine Payload | **[OK]** |
| Kein automatischer Restore | kein `startSoftwareRestoreForDevice` im EnterRecovery-Lauf | **[OK]** |

**Primärquelle Phase 2:** `exports/enter_recovery_runtime_20260711_151635/phase2_enter_recovery.txt`  
**Orchestrierung:** `exports/enter_recovery_runtime_20260711_151635/orchestrator.log`  
**Exit-Code:** `exports/enter_recovery_runtime_20260711_151635/phase2_exit_code.txt` → `0`

### Phase 1 (read-only, vor dem Request)

| Prüfpunkt | Ergebnis | Status |
|-----------|----------|--------|
| Trace Health-Check | `TRACE BEREIT` | **[OK]** |
| `AMDeviceConnect` / `StartSession` | `kAMDSuccess` | **[OK]** |
| `ENTER_RECOVERY_SENT` | `no` | **[OK]** |
| Gerät unverändert | nur GetValue, Session beendet | **[OK]** |

**Quelle:** `exports/enter_recovery_runtime_20260711_151635/phase1_preflight.txt`

---

## 3. Sichtbares Ergebnis nach EnterRecovery

### USB- und Host-Zustand

| Beobachtung | Status |
|-------------|--------|
| USB VID `0x05AC`, PID `0x1281` | **[OK]** |
| Product `Apple Mobile Device (Recovery Mode)` | **[OK]** |
| USB-Version 2.00, High Speed / 480 Mbps | **[OK]** |
| bcdDevice `0x0000` | **[OK]** |
| Konfiguration Apple Mobile Device (Recovery Mode) | **[OK]** |
| Interfaces: Recovery Bulk OUT + Apple USB Serial (Bulk IN/OUT) | **[OK]** |
| Kein USB Multiplexor, keine NCM-Interfaces | **[OK]** |
| CoreDevice State `unavailable` | **[OK]** |
| ECID identisch zu BootedOS | **[OK]** |
| CPID `0x8006` im Serial Descriptor | **[OK]** |
| BootedOS (`0x12B0`) danach nicht mehr verfügbar | **[OK]** |
| Übergang durch genau einen `AMDeviceEnterRecovery`-Request | **[OK]** |
| Kein Restore automatisch gestartet | **[OK]** |
| Kein DFU beobachtet | **[OK]** |

### UI

| Beobachtung | Status | Anmerkung |
|-------------|--------|-----------|
| Finder zeigte HomePod-Wiederherstellungsmodus | **[~]** | UI-Beobachtung; konsistent mit PID `0x1281` und Recovery-Deskriptor |
| Recovery-Zustand bestätigt | **[OK]** | API `kAMDSuccess` + USB-Baseline §1b |

---

## 4. Abgrenzung — Recovery ≠ DFU

### Recovery vs. DFU

| Aussage | Status |
|---------|--------|
| Recovery ist **nicht** DFU | **[OK]** |
| DFU (`AMDFUModeDevice`) in Traces **nicht** beobachtet | **[OK]** |
| Recovery-USB-PID **`0x1281`** (nicht Host-Proxy-only) | **[OK]** |

### Zwei belegte Übergangspfade

| Pfad | Sequenz | Auslöser | Status |
|------|---------|----------|--------|
| **Finder-Restore** (vollständig) | BootedOS `0x12B0` → Recovery → RestoreOS `0x12AC` → BootedOS `0x12B0` | Finder/Apple Devices Software-Restore | **[OK]** |
| **Direkter EnterRecovery-Test** | BootedOS `0x12B0` → Recovery `0x1281` | `AMDeviceEnterRecovery` (1×) | **[OK]** |
| DFU-Zweig | — | — | **[OK]** nicht beobachtet |

**Quellen:**  
- EnterRecovery-Lauf: `exports/enter_recovery_runtime_20260711_151635/`  
- Vollständiger Restore-Trace: `exports/recovery_trace_20260711_142207/summary.md`

### USB-PID-Referenz (AudioAccessory5,1)

| Modus | VID:PID | Status |
|-------|---------|--------|
| BootedOS | `0x05AC:0x12B0` | **[OK]** |
| Recovery | `0x05AC:0x1281` | **[OK]** |
| RestoreOS (nur bei Firmware-Restore) | `0x05AC:0x12AC` | **[OK]** (Trace 142207) |
| DFU | — | **[?]** |

---

## 5. Rohdaten-Verweise

| Ordner | Inhalt |
|--------|--------|
| `exports/enter_recovery_runtime_20260711_151635/` | Phase 1 Preflight, Phase 2 EnterRecovery, Orchestrator-Log, Status |
| `exports/recovery_trace_20260711_151636/` | Parallel-Trace zum EnterRecovery-Lauf (Baseline + begrenzte Poll-Daten) |
| `exports/recovery_trace_20260711_142207/` | Vollständiger Finder-Restore-Trace inkl. `summary.md` (Recovery/RestoreOS-Pfad) |

**Wichtige Dateien:**

```
exports/enter_recovery_runtime_20260711_151635/
  phase1_preflight.txt
  phase2_enter_recovery.txt
  phase2_exit_code.txt
  orchestrator.log
  status.md

exports/recovery_trace_20260711_151636/
  before/usb_summary.txt
  before/devicectl_list.txt
  usb_timeline.txt
  coredevice_timeline.txt

exports/recovery_trace_20260711_142207/
  summary.md
  unified_log.txt
  usb_timeline.txt
```

---

## 6. Aussagen-Tabelle

| Aussage | Status | Beweisquelle |
|---------|--------|--------------|
| Gerät ist HomePod mini `AudioAccessory5,1` | **[OK]** | `phase2_enter_recovery.txt` (`LOCKDOWN_KEY ProductType`); `before/devicectl_list.txt` |
| Hardware `B520AP`, CPID `0x8006`, BDID `0x22` | **[OK]** | `phase2_enter_recovery.txt` (`HardwareModel`, `ChipID` 32774, `BoardId` 34) |
| BootedOS-USB-PID ist `0x12B0` | **[OK]** | `recovery_trace_20260711_151636/before/usb_summary.txt` |
| Recovery-USB-PID ist `0x1281` | **[OK]** | `docs/STARTING_STATE_AND_USB_IDS.md` §3.2b |
| Recovery Product `Apple Mobile Device (Recovery Mode)` | **[OK]** | §3.2b |
| Recovery: kein Multiplexor, kein NCM | **[OK]** | §3.2b |
| CoreDevice `unavailable` in Recovery | **[OK]** | §3.2b |
| ECID in Recovery identisch zu BootedOS | **[OK]** | §3.2b; Trace 142207 §4 |
| CPID `0x8006` im Serial Descriptor (Recovery) | **[OK]** | §3.2b |
| `AMDeviceConnect` = `kAMDSuccess` (Phase 2) | **[OK]** | `phase2_enter_recovery.txt` Zeile 9 |
| `AMDeviceStartSession` = `kAMDSuccess` (Phase 2) | **[OK]** | `phase2_enter_recovery.txt` Zeile 10 |
| `AMDeviceEnterRecovery` = `kAMDSuccess` | **[OK]** | `phase2_enter_recovery.txt` Zeilen 21–25 |
| `ENTER_RECOVERY_SENT` = `yes` | **[OK]** | `phase2_enter_recovery.txt` Zeile 23 |
| Genau ein EnterRecovery-Request gesendet | **[OK]** | `phase2_enter_recovery.txt`; `orchestrator.log` (ein Phase-2-Block) |
| Keine weiteren Befehle nach dem Request | **[OK]** | `orchestrator.log` („Beobachte 120s — keine weiteren Befehle“) |
| Kein DFU, kein Firmware-Upload, kein Auto-Restore | **[OK]** | Tool-Design (`enter_recovery_once.c`); Orchestrator-Constraints; kein Restore-Log im EnterRecovery-Ordner |
| Finder zeigte Wiederherstellungsmodus | **[~]** | UI-Beobachtung; konsistent mit PID `0x1281` |
| BootedOS nach Request nicht mehr verfügbar | **[OK]** | `0x12B0` → `0x1281`; CoreDevice `unavailable` |
| Recovery-Zustand bestätigt | **[OK]** | `kAMDSuccess` + USB-Baseline §1b |
| Recovery ≠ DFU | **[OK]** | Trace 142207 `summary.md`; kein `AMDFUModeDevice` |
| Finder-Restore-Pfad: BootedOS → Recovery → RestoreOS `0x12AC` → BootedOS | **[OK]** | `recovery_trace_20260711_142207/summary.md` |
| Direkter EnterRecovery: BootedOS `0x12B0` → Recovery `0x1281` | **[OK]** | §1b; `phase2_enter_recovery.txt` |
| DFU weiterhin nicht beobachtet | **[OK]** | Traces; kein DFU-Attach |
| ECID-Kontinuität über Mode-Wechsel | **[OK]** | §1b; Trace 142207 §4 |
| Post-EnterRecovery USB in Trace 151636 vollständig geloggt | **[?]** | Poll endet ~15:17Z; Phase 2 um 16:55Z |

---

## 7. Kurzfazit

Der kontrollierte Lauf am **2026-07-11** belegt für den eigenen HomePod mini (`AudioAccessory5,1`, `B520AP`, CPID `0x8006`, BDID `0x22`):

1. **Lockdown-Session erfolgreich** (`Connect` + `StartSession` = `kAMDSuccess`).
2. **Einmaliger `AMDeviceEnterRecovery`-Aufruf erfolgreich** (`kAMDSuccess`, `ENTER_RECOVERY_SENT=yes`).
3. **Recovery-USB-Baseline bestätigt:** `0x05AC:0x1281`, Product `Apple Mobile Device (Recovery Mode)`, Recovery Bulk + USB Serial, kein NCM/Mux, CoreDevice `unavailable`, ECID unverändert.
4. **Keine Folgebefehle**, kein DFU, kein Firmware-Upload, kein automatischer Restore.
5. **Drei belegte Modi:** BootedOS `0x12B0` · Recovery `0x1281` · RestoreOS `0x12AC` (nur bei Finder-Restore); DFU **[?]**.

**Artefakt-Root:** `exports/enter_recovery_runtime_20260711_151635/`
