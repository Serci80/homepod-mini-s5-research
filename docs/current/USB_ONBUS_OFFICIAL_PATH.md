# Offizieller Weg zurück zu `going on bus`

**Methode:** Nur RE — audioOS kernelcache `23L471`/`b520`, iBoot-IM4P (begrenzt), restoreOS-Flags, `AppleUSBCController`.  
**Keine** Perform-/UVDM-Experimente.  
**Datum:** 2026-08-05

## Verdict

Der offizielle Soft-Connect ist **`AppleSynopsysOTGDevice::goOnBus`** („going on bus“).  
Davor muss **`AppleUSBCController`** den Pod als **UFP / USB Device** freigeben — mit Ace auf **`AppleAceHWMaxPowerState`** (`SSPS`) und **`usbDataConnect(connected=true)`**.

Aus dem aktuellen CC/UVDM-Zustand ist der **einzige belegte, plattformübliche Re-Entry ohne bereits vorhandenen Mux:**

1. **Kaltstart / voller Power-Cycle** bei Datenkabel → BootedOS startet die Kette neu → historisch `0x12B0` (H-BOOT-014).  
2. Danach erst: Lockdown → iBoot Recovery `0x1281` → restoreOS `0x12AC` (offizielle Apple-Restore-Leiter).

iBoot/restoreOS **ersetzen** die BootedOS-`goOnBus`-Kette nicht magisch über CC-only; sie brauchen eigenen USB-Gadget-Start **nach** Boot in denselben Modus bzw. SecureROM-DFU.

## 1. Offizielle Zustandsmaschine (audioOS) — BELEGT

```
plugPresent + Ace HW enabled
        │  anti: "forcing disconnected as hardware not enabled (yet)"
        ▼
setSystemPowerState → Ace-4CC 'SSPS'
        │  Ziel: AppleAceHWMaxPowerState
        │  anti: "Forced Disconnected (SPS != AppleAceHWMaxPowerState)"
        │  anti: "SSPS blocked due to forced usb device role and UFPf"
        │  anti: "SSPS transition … skipped, waiting for USB"
        ▼
handleAccessoryUSBMode → usbMode
        │  Ziel: "USB Mode: UFP (connected to host)"
        │        "USB Mode: Ace is a USB Device"
        │  anti: Forced Disconnected (Not yet operating)
        │        USB Mode: Disabled | No USB Link
        │        DFUf does not claim DataConnection/USB2Connection
        ▼
DataConnection / USB2Connection bits = true
        ▼
usbDataConnect(type, connected=true)
        │  (Detect/Monitor-Pfad: Ace-4CC 'USBd')
        ▼
updatedUSB → "requesting reprobe"
        ▼
kIOAccessoryManagerMessageUSBConnectChange
        ▼
[optional] IOUSBDeviceController:
        ForceOffBusDisable  ("no longer forcing device off USB due to …")
        oder GoOffAndOnBus
        ▼
AppleSynopsysOTGDevice:
        PHY power on → goOnBus → "going on bus"
        │  anti: ForceOffBus noch gehalten
        │        "going away from bus"
        │        "cable not connected"
        │        "device is in disconnected state"
        ▼
Host: Connect / ENUMDONE → AppleUSBDeviceMux + NCM → PID 0x12B0
```

### Kern-APIs (KC-Strings)

| Stufe | Symbol / Log | Label |
|-------|----------------|--------|
| Power | `setSystemPowerState`, `'SSPS'`, `AppleAceHWMaxPowerState` | **BELEGT** |
| Mode | `handleAccessoryUSBMode`, `USB Mode: UFP (connected to host)` | **BELEGT** |
| Daten | `usbDataConnect`, `usbDataDetect`, `usbDataMonitor`, `'USBd'` | **BELEGT** |
| Wake (nicht Connect) | `configureUSBRemoteWakeup`, `'USBw'` | **BELEGT** (Remote-Wake, nicht Gadget-Enable) |
| Reprobe | `updatedUSB … requesting reprobe` | **BELEGT** |
| Off-Bus-Gate | `ForceOffBusEnable` / `ForceOffBusDisable` / `GoOffAndOnBus` | **BELEGT** |
| Soft-Connect | `goOnBus` → `going on bus` | **BELEGT** |

**Default-Annahme ohne expliziten Connection-Type:**  
`No connection type specified. Assuming USB as UFP until told otherwise` — **BELEGT**.

## 2. Was den offiziellen Pfad blockiert (aus RE)

| Blocker | Quelle | Wirkung |
|---------|--------|---------|
| SPS ≠ MaxPower | `AppleUSBCController` | USB Mode Forced Disconnected |
| Noch nicht operating | ditto | Forced Disconnected |
| Mode **`DFUf`** | ditto | claimt **kein** DataConnection/USB2/3/UFP |
| Mode **`UFPf`** (+ forced device role) | TC/HPMInterface im KC | **SSPS blocked** |
| `hpmusbcdisable` boot-arg | `AppleUSBCController::start` | Controller bypass |
| `ForceOffBusEnable` gehalten | `IOUSBDeviceController` | bleibt off bus trotz Disable-Ignore-Pfad |
| Synopsys „cable not connected“ / disconnected | `AppleSynopsysOTGDevice` | kein `goOnBus`-Erfolg |

## 3. iBoot

| Fakt | Label |
|------|--------|
| iBEC/iBSS-IM4P: nutzbare USB-Gadget-Strings **nicht** extrahierbar (komprimiert; nur `Dfup`-Fragment) | **BELEGT** |
| Offizieller Recovery-USB = iBoot → Host-PID **`0x1281`** | **BELEGT** (Projektmatrix) |
| Offizieller Soft-Einstieg: Lockdown `EnterRecovery` **über bestehenden Mux** | **BELEGT** (Phase 3.2) |

**Folgerung:** iBoot ist der offizielle Gadget-Host für Recovery, aber **kein** Reparaturpfad aus CC-only ohne vorherigen USB- oder SecureROM-DFU-Kanal. **STARKE INFERENZ**

## 4. restoreOS

| Fakt | Label |
|------|--------|
| `AppleUSBCController` führt `_isRestoreOS` | **BELEGT** |
| Host-PID RestoreOS **`0x12AC`** nach Finder-Restore | **BELEGT** |
| KC: `Run In RestoreOS` / BootedOS Image-Load-Gates | **BELEGT** |

restoreOS nutzt dieselbe Ace/UDC-Familie mit Restore-Flag — Einstieg nur über die Apple-Restore-Leiter (Recovery/DFU), nicht über CC/UVDM allein. **STARKE INFERENZ**

## 5. Offizielle Re-Entry-Vektoren (geordnet)

| Prio | Vektor | Warum „offiziell“ | Erreichbarkeit jetzt |
|------|--------|-------------------|----------------------|
| **1** | **Power-Cycle / Kaltboot** mit Datenkabel | Setzt Ace-SPS + UDC/soft-disconnect zurück; BootedOS durchläuft `SSPS→UFP→usbDataConnect→goOnBus` von allein | **Primär** — historisch bewiesen als Zustand mit `0x12B0` |
| **2** | Darwin-Selbstheilung | Ace-IRQ → `updatedUSB` → reprobe → erneut Mode/Connect | Mechanismus **BELEGT**; ob aus Soft-Hold/DFUf erreichbar: **UNBEKANNT** |
| **3** | `ForceOffBusDisable` / `GoOffAndOnBus` | Interne `USBDeviceCommand`-API am `IOUSBDeviceController` | **BELEGT** API; Requester-Name nur als `"%s"` — ohne Device-Log nicht zuordenbar |
| **4** | iBoot `0x1281` | Offizieller Recovery-Gadget | Braucht Mux-`EnterRecovery` **oder** HW/DFU-Pfad — CC-only: **blockiert** |
| **5** | restoreOS `0x12AC` | Offizieller Restore-Gadget | Nach (4) bzw. DFU — **nicht** direkter CC-Fix |

**Nicht offiziell / out of scope:** UVDM Perform `0x12`, Host-HPM-Zwang, macvdmtool-Actions.

## 6. Antwort auf „Weg zurück“

**Software-Sollzustand:** Ace MaxPower + UFP/Device + `usbDataConnect(true)` + kein ForceOffBus → **`goOnBus`**.

**Praktischer offizieller Weg ohne weitere Performs:** Gerät **vollständig neu booten** (Netz trennen/Power-Cycle), Datenkabel am Host lassen, auf Host-Connect/`0x12B0` warten. Das ist der einzige RE-gestützte Weg, der die gesamte Ace→UDC-Kette ohne vorausgesetzten Mux neu anstößt.

Erst wenn `goOnBus` wieder greift, sind iBoot-Recovery und restoreOS wieder die kanonischen Apple-Folgeschritte.

## Artefakte

```
artifacts/usb_onbus_path_phase51/
  logs/official_path.json
  logs/usbc_ufp_path.txt
  logs/usbc_methods.txt
  logs/gobus_blockers.txt
  logs/ace_4cc_usb.txt
  logs/force_off_bus_msgs.txt
docs/USB_ONBUS_OFFICIAL_PATH.md
```
