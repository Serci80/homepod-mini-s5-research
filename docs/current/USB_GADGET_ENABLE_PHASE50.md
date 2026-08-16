# PHASE 5 – HomePod USB Gadget Enable

**Frage:** Wer führt `Device enables USB gadget` aus — und warum kommt nie Host-`Connect`?  
**Scope:** Geräteseite only (iBoot / restoreOS / UDC / PHY / Gadget / DRD).  
**Nicht:** AppleHPM, Finder, UVDM Action `0x12`.  
**Quellen:** audioOS kernelcache `23L471` / `b520` Strings (`H-IPSW-1`), H-BOOT-014 (positiver Enum), Phase 4.2/4.3 (Host ConnectCount=0).  
**Datum:** 2026-08-05

## Kurzantwort

| Rolle | Wer | Was |
|-------|-----|-----|
| **Elektrisches Connect (D+/Soft-Connect)** | **`AppleSynopsysOTGDevice`** über **`IOUSBDeviceController`** | Log: `going on bus` / `ForceOffBus*` / `GoOffAndOnBus` |
| **PHY-Power/Clock** | **`AppleT8006USBPhy`** (`AppleUSBPhy`) | `enablePhyPower`, `enableDeviceClock`, `setOTGConnectionSpeed` |
| **USB-C Daten-Freigabe vor UDC** | **`AppleUSBCController`** (ACE am Pod) | `DataConnection` / `USB2Connection` / `_usbcEnabled` |
| **Gadget-Funktionen nach Connect** | **`AppleUSBDeviceMux`** + **`AppleUSBDeviceNCM`** | IF0 Mux + Dual-NCM → Host sieht `0x12B0` |
| **iBoot** | eigener USB-Stack nur in Recovery | PID `0x1281` — **nicht** der BootedOS-Gadget-Enabler |
| **restoreOS** | Darwin + `_isRestoreOS` in `AppleUSBCController` | PID `0x12AC` — gleicher UDC/PHY-Pfad, andere Config |

**Warum nie Connect (Host):** Solange der Pod **nicht** „on bus“ geht, bleibt XHCI `ConnectCount=0`. Live liegt der Bruch **vor** Enum — PD/UVDM (`0x7700`) ja, Gadget-Soft-Connect nein.

## 1. Device-Stack (BootedOS / audioOS) — BELEGT

Aus `kernelcache_decompressed.strings.txt` (IPSW AudioAccessory5,1 / 23L471):

```
AppleUSBCController          → USB-C/ACE: DataConnection, USB2/3Connection, _usbcEnabled
        ↓
AppleT8006USBPhy / AppleUSBPhy
        → enablePhyPower / enableDeviceClock / setOTGConnectionSpeed
        ↓
AppleNubSynopsysOTGDevice → AppleSynopsysOTGDevice   (Dual-Role / Device Controller)
        → "going on bus" | soft-disconnect-interval | ForceOffBus*
        ↓
IOUSBDeviceController
        → kIOUSBDeviceCommandForceOffBusEnable/Disable
        → kIOUSBDeviceCommandGoOffAndOnBus
        ↓
IOUSBDeviceInterface(s)
        ↓
AppleUSBDeviceMux  +  AppleUSBDeviceNCM     (Gadget Drivers)
        ↓
Host enum: VID 0x05AC / PID 0x12B0 (Mux + 2×NCM)   [H-BOOT-014 BELEGT]
```

Bundle-Pfade im KC (Personality):  
`IOUSBDeviceFamily.kext/PlugIns/AppleSynopsysOTGDevice.kext`,  
`AppleUSBDeviceMux.kext`, `AppleUSBDeviceNCM.kext`.

### Soft-Connect = Host-Connect

| String / Command | Bedeutung | Label |
|------------------|-----------|--------|
| `going on bus` | UDC hängt sich an den Bus (Soft-Connect / D+-Pull-up-Pfad) | **BELEGT** |
| `Not on bus` / `device not on bus yet` | kein Attach-Signaling | **BELEGT** |
| `soft-disconnect-interval` | bewusste Soft-Disconnect-Unterstützung | **BELEGT** |
| `ForceOffBusEnable` / `ForceOffBusDisable` | Bus zwangsweise ab / wieder zu | **BELEGT** |
| `GoOffAndOnBus` | Re-Attach-Zyklus | **BELEGT** |

Das ist der Schritt, den der Mac als **XHCI Connect** sieht. Ohne „on bus“: **kein** `IOUSBHostDevice`.

### PHY (S5 / t8006)

| Komponente | Beleg |
|------------|--------|
| SoC | S5 · Platform `t8006` · Board `B520AP` |
| Treiber | `AppleT8006USBPhy` (+ generisches `AppleUSBPhy`) |
| Enable-API | `enablePhyPower`, `enableDeviceClock`, `setOTGConnectionSpeed` |
| Clocks | `usbphyclk`, `usbphy-frequency` |

**S5 USB PHY** ist die Hardware; **wer einschaltet** ist der Darwin-Treiber `AppleT8006USBPhy` / `AppleUSBPhyServiceClient`, typisch getrieben vom OTG/UDC-Start — nicht Userspace, nicht Mac-HPM.

### Dual-Role Controller

`AppleSynopsysOTGDevice` = Synopsys **OTG** (Device/Host-fähig). Am HomePod im Mac-Kabel-Betrieb: **Device/UFP**-Pfad (Host-Enum `0x12B0`).  
`setOTGConnectionSpeed` am PHY steuert OTG-Link-Geschwindigkeit.

## 2. Wer *entscheidet*, dass der Gadget enablen darf?

### AppleUSBCController (Pod-ACE) — Gate vor UDC

Kritische Statusbits (KC-Logs):

- `dataStatusReg.bits.DataConnection`
- `dataStatusReg.bits.USB2Connection` / `USB3Connection`
- `_usbcEnabled`
- `handleAccessoryUSBMode` → `Reporting usbMode = %u`
- Boot-Arg **`hpmusbcdisable`**: „Bypassing operation“ → USB-C-Controller startet nicht

DFU-Firmware-Mode-String **`DFUf`**: explizit *„does not claim DataConnection / USB2Connection / USB3Connection / UFP dataRole“* — **BELEGT**.  
→ Ein DFUf-/Sonderzustand kann Datenverbindung **absichtlich nicht** claimen.

**STARKE INFERENZ:** Ohne `DataConnection`/`USB2Connection` und `_usbcEnabled` kommt der Synopsys-UDC nicht sinnvoll „on bus“ → Host nie Connect.

### Gadget-Treiber (nach Connect)

| Treiber | Aufgabe | Wann relevant |
|---------|---------|----------------|
| `AppleUSBDeviceMux` | Multiplexor IF0 | erst nach Interface-Activate (`kMessageInterfaceWasActivated`) |
| `AppleUSBDeviceNCM` | Dual-NCM | `HostAttached` / Link Up **nach** Enum (xref_1g) |

Sie erzeugen **kein** Connect; sie füllen das Composite **nach** Soft-Connect.

## 3. iBoot

| Fakt | Label |
|------|--------|
| iBSS/iBEC-String-Extracts: praktisch **keine** UDC/PHY/Gadget-Literale (nur `Dfup`-Fragment) | **BELEGT** (H-IPSW-1g / DFU-xref) |
| Consumer-Recovery-USB = iBoot → Host-PID **`0x1281`** | **BELEGT** (H-BOOT-004/DFU-xref) |
| SecureROM-DFU `0x1227` = **unterhalb** iBoot; nie live beobachtet | **BELEGT** |

**iBoot** ist der Actor nur, wenn das Gerät **in iBoot/Recovery** ist.  
Im aktuellen Live-Zustand (UVDM `0x7700`, dunkler Pod nach Hold/DFU-Actions, **kein** `0x1281`): iBoot ist **nicht** der laufende Gadget-Enabler — entweder Darwin soft-disconnected oder Pre-Darwin/Sonderzustand ohne UDC-on-bus. **STARKE INFERENZ**

## 4. restoreOS

| Fakt | Label |
|------|--------|
| Host-PID RestoreOS **`0x12AC`** (historisch Finder-Restore) | **BELEGT** |
| KC: `AppleUSBCController` loggt `_isRestoreOS: %s` | **BELEGT** |
| Gleiche Familie: Synopsys OTG + DeviceMux/NCM (Darwin restore) | **STARKE INFERENZ** |

restoreOS **ist** ein Gadget-Enable-Kontext — aber nur nach erfolgreichem Restore-Einstieg. Es erklärt nicht den Live-CC-only-Zustand.

## 5. Mapping auf „Warum niemals Connect?“

Host-Messung (Phase 4.2/4.3, unverändert relevant):

- `TransportsActive = (CC)` · USB2/3 `Active=No` · XHCI **ConnectCount=0**

Device-seitige Erklärung (Phase 5):

```
ACE/PD spricht (UVDM 0x7700)     ← läuft
     │
     ✗ DataConnection / USB2 path / _usbcEnabled   ← Gate (AppleUSBCController)
     ✗ oder PHY nicht clocked/powered              ← AppleT8006USBPhy
     ✗ oder UDC ForceOffBus / soft-disconnect      ← SynopsysOTG / IOUSBDeviceController
     │
     ⇒ kein "going on bus"
     ⇒ kein D+ Attach
     ⇒ Host ConnectCount bleibt 0
```

| Hypothese | Bewertung |
|-----------|-----------|
| Mac-Port/Auth blockiert | **verworfen** für diesen Fokus — Host Ready/Authorized (Phase 4.2) |
| Mux/NCM-Treiber „vergessen“ Enum | **verworfen** — greifen erst nach Connect |
| iBoot hält Gadget absichtlich aus | nur wenn in iBoot; Live-PID nicht `0x1281` → **unwahrscheinlich** als Ist-Zustand |
| ACE `DataConnection=0` / soft-disconnect nach Hold | **STARKE INFERENZ** (passt zu PD ohne USB-Daten) |
| `DFUf`-artiger Zustand ohne USB2 claim | **HYPOTHESE** (Strings existieren; Live-Mode-String nicht auslesbar ohne Device-Log) |
| Kabel ohne D+/D− | **möglich**; Host-Kontrastgerät am selben Kabel **FEHLEND** diese Session |

## 6. Actor-Tabelle (Auftragsliste)

| Untersuchungsziel | Actor / Ort | Enable-Schritt | Label |
|-------------------|-------------|----------------|--------|
| USB Device Controller | `AppleSynopsysOTGDevice` | `going on bus` | **BELEGT** |
| D+ Pull-up / Soft-Connect | UDC + PHY (`ForceOffBus*`, soft-disconnect) | Soft-Connect on | **BELEGT** (SW); Pad-Messung **FEHLEND** |
| S5 USB PHY | `AppleT8006USBPhy` | Power+Clock enable | **BELEGT** |
| `AppleUSBDeviceController` | Klasse heißt **`IOUSBDeviceController`** | Commands OffBus / GoOffAndOnBus | **BELEGT** |
| USB Gadget Driver | `AppleUSBDeviceMux`, `AppleUSBDeviceNCM` | nach Activate | **BELEGT** |
| Dual Role Controller | Synopsys OTG Device | Device-Mode on bus | **BELEGT** |
| iBoot | iBoot USB (Recovery) | eigener Enum `0x1281` | **BELEGT** Existenz; **nicht** Live-Actor |
| restoreOS | Darwin + `_isRestoreOS` | wie BootedOS-UDC | **BELEGT** Flag; Enum historisch |

## 7. Was Phase 5 *nicht* braucht

- Weitere Analyse von Mac-`AppleHPM` / Finder / Perform `0x12`
- Erwartung, dass Gadget-Treiber allein Connect erzeugen

## 8. Nächste Messungen (nur Beobachtung / Device-Log, kein 0x12)

1. Kontrastkabel/-gerät: beweist oder falsifiziert Kabel-D+.  
2. Wenn irgendwann wieder `0x12B0`: bestätigen `going on bus`-Pfad (indirekt via Enum).  
3. Device-syslog (nur mit Mux): `AppleUSBCController` `DataConnection` / `USB2Connection` / `_usbcEnabled`.  
4. Kein UVDM-Perform, bis ein Connect-Ereignis existiert.

## Artefakte

```
artifacts/usb_gadget_phase50/
  REPORT.md                 (diese Datei kurz)
  logs/kc_udc_core_hits.txt
  logs/kc_AppleUSBCController.txt
  logs/kc_onbus_restore.txt
  logs/kc_phy.txt
  logs/kc_mux.txt
docs/USB_GADGET_ENABLE_PHASE50.md
```
