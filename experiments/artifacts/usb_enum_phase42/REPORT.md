# Phase 4.2 – USB Enumeration / Lockdown Root Cause

**Fokus:** Nur USB-Enumeration (kein UVDM-/Entitlement-/Kernel-RE)  
**Live:** 2026-08-02 · Port-USB-C@**2** · Mac16,12 · macOS 26.2  
**Policy:** Beobachtung only

## 1. Root-Cause-Hypothese

**STARKE INFERENZ (nahe BELEGT durch Port-State):**

Der HomePod hängt am Mac über **CC/PD** (`ConnectionActive=Yes`), aber die **USB-Daten-Transports USB2 und USB3 sind nicht Active**.  
`TransportsActive = ("CC")` trotz `TransportsProvisioned = ("CC","USB3","USB2")`.  
XHCI meldet **`kPortStatConnectCount = 0`** → kein `IOUSBHostDevice` → usbmuxd hat nichts → kein Lockdown/AMP-USB-Gerät.

Kurz: **PD/CC-Link ohne aktiven USB-Datenlink** — nicht „Mac kennt HomePod nicht“, sondern **Host-USB-Stack sieht kein Device**.

Ursache *warum* USB2/3 nicht Active (Kabel / Gerät sendet kein Gadget / Soft-Zustand): **UNBEKANNT** (gerät- oder physikseitig); Host-Effekt: **BELEGT**.

---

## 2. Belegte Fakten (neu gemessen)

| Fakt | Wert | Label |
|------|------|--------|
| `IOUSBHostDevice` / Interface Count | **0** | **BELEGT** |
| IOUSB-Tree | nur 2× `AppleT8132USBXHCI`, keine Devices | **BELEGT** |
| Port-USB-C@2 `ConnectionActive` | Yes | **BELEGT** |
| `TransportsProvisioned` | CC, USB3, USB2 | **BELEGT** |
| `TransportsActive` | **nur CC** | **BELEGT** |
| USB2/USB3 `Active` | No | **BELEGT** |
| USB2/USB3 `DataRate` / Description | 0 / **None** | **BELEGT** |
| USB2/USB3 `DriverStatusDescription` | **Ready** (Status 2) | **BELEGT** |
| USB2/USB3 `DataRole` | Host, Policy Authorized | **BELEGT** |
| XHCI `usb-drd1-port-*` `UsbCPortNumber` | 2 | **BELEGT** |
| XHCI `kPortStatConnectCount` | **0** | **BELEGT** |
| `IOAccessoryUSBConnectString` | `"Device"` | **BELEGT** |
| `IOAccessoryUSBActive` / SuperSpeedActive | Yes / Yes | **BELEGT** (Flags; widerspricht Active-Transport — siehe unten) |
| `usbmuxd` | running (pid 141) | **BELEGT** |
| `AMPDeviceDiscoveryAgent` | running | **BELEGT** |
| `AMPDevicesAgent` | LaunchAgent gelistet, Prozess nicht dauerhaft aktiv | **BELEGT** |
| CoreDevice `HomePod` | **unavailable** · Model AudioAccessory5,1 | **BELEGT** |
| CoreDevice `Focus-RS` iPhone | available (paired) | **BELEGT** (Kontrast) |

**Flag-Spannung:** Accessory meldet USB Active/Device/SS, aber `TransportsActive` enthält kein USB2/3 und XHCI ConnectCount=0.  
→ Accessory-/Policy-Flags ≠ „USB-Datenlink steht“. **BELEGT** Widerspruch; Deutung: Flags beschreiben Absicht/Capability, nicht den aktiven Host-Datenpfad. **STARKE INFERENZ**

---

## 3. Neue Erkenntnisse gegenüber Phase 4.0

| Phase 4.0 | Phase 4.2 (neu) |
|-----------|-----------------|
| „Fehlt UVDM-Client-Entitlement“ für UVDM-Host | **Irrelevant für fehlende USB-Enum** — Enum bricht **vorher** ab |
| Infrastruktur UVDM da | Bestätigt nur als CC-Nebenkanal; **nicht** Untersuchungsziel |
| — | **Konkreter Bruchpunkt:** `TransportsActive` ohne USB2/USB3 |
| — | **XHCI ConnectCount=0** als Beweis: kein Host-Attach |
| — | CoreDevice kennt HomePod als **unavailable** (Netz-/Persistenz-Identität ohne USB) |
| — | USB2/3 Host-seitig **Ready + Authorized**, aber **DataRate None** |

---

## 4. Antworten auf die 10 Fragen (knapp)

1. **Nur USB oder auch Netz?** Beides möglich: USB-Mux (EnterRecovery-Pfad) **und** Bonjour/CoreDevice/Wireless-Buddy. Live: **kein** USB-Gerät; CoreDevice-Eintrag **unavailable**; Companion-Bonjour zeigt andere Instanzen auf Wi‑Fi — nicht als Ersatz für Mux-EnterRecovery belegt. **BELEGT** / Netz-EnterRecovery: **UNBEKANNT** Wirksamkeit.

2. **Prozesse vor IOUSBHostDevice?** Port/HPM → (USB2/3 Active) → XHCI Connect → IOUSBHost. Live stoppt nach CC. usbmuxd/AMP laufen **vorher schon**, warten auf Attach. **BELEGT**

3. **Wer spricht mit IOUSBHost / usbmux / AMP / MD?** Nach Enum: Kernel USBHostFamily → usbmuxd (IF0) → MobileDevice → AMPDevices*. Ohne Device: nur Idle-Daemons. **BELEGT**

4. **Erster Lockdown-Handshake?** Host: usbmuxd nach Mux-Claim; Gerät: lockdownd. Ohne IF0 kein Handshake. **STARKE INFERENZ**

5. **VID/PID AudioAccessory5,1:** VID immer `0x05AC`. USB: BootedOS **`0x12B0`**, Recovery **`0x1281`**, DFU **`0x1227`** (nie beobachtet). PD/UVDM-Identität **`0x7700`**. **BELEGT** (H-BOOT-004 + Live UVDM-PID)

6. **Wann lädt IOUSBHost den Device Tree?** Nach erfolgreichem XHCI-Connect/Enum — live **nie**. **BELEGT**

7. **Wann wird usbmuxd „aktiv“?** Daemon läuft immer; **gerätbezogen aktiv** erst mit Multiplexor-IF an einem `IOUSBHostDevice`. **BELEGT**

8. **AMP/Configurator ohne klassische Enum?** Discovery-Agent ja; **kein** belegter HomePod-USB/Restore ohne `0x12B0`. CoreDevice unavailable. **STARKE INFERENZ:** ohne USB-Enum kein AMP-Restore-Gerät.

9. **Interne HomePod-Discovery?** AMP „HomePod Software Updates“, CoreDevice Model-String, Companion-Bonjour, Sharing — **keine** zweite USB-Enum-Schicht gefunden. **BELEGT** (Strings/Prozesse)

10. **Sonderfall PD ohne Daten-Enum?** **Ja — genau der Live-Zustand.** **BELEGT**

---

## 5. Artefakte

```
artifacts/usb_enum_phase42/
  REPORT.md
  flow_diagram.md
  logs/ioreg_Port_USB_C_2_full.txt
  logs/ioreg_port2_USB2_USB3.txt
  logs/xhci_drd1_hs.txt
  logs/processes_discovery.txt
  logs/devicectl_list.txt
  …
docs/USB_ENUM_PHASE42.md
```

---

## 6. Flow-Diagramm

Siehe `flow_diagram.md` (Bruch bei `TransportsActive`).

---

## 7. Nächste Experimente (priorisiert, legitim, observational)

| Prio | Experiment | Erfolgskriterium | Risiko |
|------|------------|------------------|--------|
| **1** | Anderes USB-C-**Datenkabel** / anderer Mac-Port; Watch `TransportsActive` + XHCI `ConnectCount` | USB2 oder USB3 in `TransportsActive`; ConnectCount≥1; PID 0x12B0 | gering |
| **2** | Power-Cycle HomePod bei gestecktem Datenkabel; gleiche Watch | wie 1 | gering |
| **3** | Bei Erfolg: `idevice_id -l` (read-only) | UDID gelistet | gering |
| **4** | Kontrast: bekannt gutes USB-Gerät am selben Port (Stick/Phone) | Enum OK → Port/Host intakt | gering |
| **5** | Optional: Charge-only vs Datenkabel A/B | Charge-only: nur CC; Daten: USB Active | gering |

**Nicht** in dieser Phase: EnterRecovery, Restore, UVDM-Writes.

---

## 8. Handlungsempfehlung

1. **Sofort:** Physischen **USB-Datenlink** herstellen/prüfen (Kabel/Port) — Host ist Ready/Authorized, wartet auf Connect.  
2. **Messgröße:** `TransportsActive` muss USB2/USB3 enthalten **und** XHCI `ConnectCount` > 0.  
3. Erst danach Lockdown/EnterRecovery-Pfad (Phase 3.2/4.1).  
4. UVDM/Entitlements bleiben für Recovery **außerhalb** der kritischen Pfadkette.
