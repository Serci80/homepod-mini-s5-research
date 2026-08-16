# TRANSPORT-GATE – Phase 4.3

**Status:** Beobachtung + Rekonstruktion — **keine** Perform-Actions  
**Datum:** 2026-08-05  
**Live-Port:** `Port-USB-C@1` · `SOPMfgString=HomePod` · SOP-PID **`0x7700`**

## Kurz-Verdict

Der Host hat USB2/USB3 **provisioniert**, als **Host** **Ready/Authorized**, aber **nicht Active**.  
`0x0606`/`0x0106` ändern diesen Gate nicht. Finder fehlt aus demselben Grund: ohne `TransportsActive∋USB2|USB3` kein XHCI-Connect, kein `0x12B0`, kein usbmux.

## 1. Vergleich: Jetzt vs. USB-Daten aktiv

| Merkmal | Live jetzt (CC-only) | Positiv: H-BOOT-014 (2026-07-22) | Label |
|---------|----------------------|----------------------------------|--------|
| PD/CC | `ConnectionActive=Yes`, AppleUVDM | USB-Datenenumeration vorhanden | **BELEGT** / **BELEGT** |
| SOP-Identität | PID **`0x7700`**, Mfg HomePod | (USB) Product **HomePod** | **BELEGT** |
| `TransportsProvisioned` | `CC, USB3, USB2` | nicht erfasst | **BELEGT** (jetzt) |
| `TransportsActive` | **`("CC")` only** | nicht erfasst; Enum beweist Datenlink | **BELEGT** / **STARKE INFERENZ** |
| USB2/3 `Active` | **No** | — | **BELEGT** |
| USB2/3 `DataRate` | **None** | USB HS (`bcdUSB 0x0210`, Speed-Felder) | **BELEGT** |
| USB2/3 Role | Host, Policy Authorized, Driver Ready | Host enum erfolgreich | **BELEGT** |
| XHCI `ConnectCount` | **0** | ≥1 (implizit durch Device) | **BELEGT** / **STARKE INFERENZ** |
| `IOUSBHostDevice` | **0** | **1×** `0x12B0` Mux+Dual-NCM | **BELEGT** |
| Finder / usbmux | nein | ja (`ideviceinfo`, Mux) | **BELEGT** |
| Sink am Host | — | `UsbPowerSinkAllocation=500` mA | **BELEGT** (historisch) |

**Live-Kontrast iPhone/anderes Apple-USB am selben Port:** nicht gesteckt → **FEHLEND** in dieser Session.  
Historischer Kontrast Phase 4.2: CoreDevice „Focus-RS“ iPhone available (paired) — **Netz**, nicht als Port-`TransportsActive`-Dump.

Phase 4.2 (2026-08-02, damals `@2`): **identisches** CC-only-Muster — **BELEGT**.

## 2. Live-Portzustand (Detail)

```
Port-USB-C@1
  ConnectionActive = Yes
  TransportsProvisioned = (CC, USB3, USB2)
  TransportsActive      = (CC)          ← Gate
  PortDataRole / USB2|3 DataRole = Host
  USB2|3: Active=No, DataRate=None, Driver=Ready, Auth=Policy Authorized
  IOAccessoryUSBActive=Yes, ConnectString=Device, SuperSpeedActive=Yes
  AppleUVDM unter CC/SOP aktiv
  SOP Metadata: VID 0x05AC, PID 0x7700, VDO Count 3
  XHCI usb-drd0-port-hs (UsbCPort=1): kPortStatConnectCount=0
```

**Flag-Spannung (weiterhin):** Accessory meldet USB Device/SS „aktiv“, IOPort zeigt USB-Transports **nicht** Active, XHCI Connect **0**.  
→ Accessory-Flags ≠ elektrischer/Host-Datenlink. **BELEGT**

### PD Identity (SOP VDOs)

| VDO | Bytes | LE-Wort | Auswertung |
|-----|-------|---------|------------|
| ID Header | `ac0500d5` | `0xd50005ac` | VID `0x05AC`; **USB Host Capable=1**, **USB Device Capable=1**; **Modal Operation=0** |
| (2) | `00000000` | 0 | — |
| Product | `84200077` | `0x77002084` | Apple-Metadata: Product ID **`0x7700`**, bcdDevice **`0x2084`** |

**BELEGT:** Partner behauptet USB-Device-Fähigkeit per PD.  
**BELEGT:** Kein Modal/Alt-Mode-Bit — DP/CIO-Alt-Mode ist **nicht** Voraussetzung für den hier fehlenden USB2-HS-Pfad.

## 3. Was `TransportsActive` bedeutet

Zwei Stufen im IOPort/HPM-Modell (**STARKE INFERENZ**, gestützt durch Live-Nodes):

1. **Provisioned** — Policy/Contract erlaubt den Transport (Nodes USB2/USB3 existieren, TRM supervised, Auth ok).  
2. **Active** — Link wirklich oben (`Active=Yes`, `DataRate≠None`, Eintrag in `TransportsActive`) → erst dann XHCI-Connect.

Live steckt der Bruch **zwischen 1 und 2**.

## 4. Rekonstruktion: Was USB2/USB3 nach Active bringt

### Braucht es **nicht** (für USB2-HS / Finder-Mux)

| Mechanismus | Rolle | Bewertung |
|-------------|-------|-----------|
| DP / CIO **Alt Mode** EnterMode | SS-Lanes für Display/TB | **Nicht** nötig für USB2 D+/D−; Modal=0 live. **STARKE INFERENZ** |
| UVDM Perform `0x0606` / `0x0106` | Soft-Flags am Ziel | ACK’d, **TransportsActive unverändert**. **BELEGT** |
| Weitere HPM-UserClient-Writes | — | **Kein** Beleg, dass sie den Gate ersetzen; Policy: keine Performs bis Gate verstanden |

### Braucht der Host-Stack typischerweise

```mermaid
sequenceDiagram
  participant Cable
  participant CC as CC/PD
  participant HPM as AppleHPM/IOPort
  participant PHY as TypeC PHY/Mux
  participant XHCI as XHCI DRD
  participant Dev as HomePod USB Device

  Cable->>CC: Attach + PD Explicit Contract
  CC->>HPM: Partner Identity (Device Capable)
  HPM->>HPM: TransportsProvisioned += USB2/USB3
  Note over HPM: Host Ready + Authorized (live OK)
  Dev->>PHY: Enable UFP USB device (D+ pull-up / SS RX-detect)
  PHY->>HPM: USB2/USB3 link sense
  HPM->>HPM: TransportsActive += USB2/USB3
  HPM->>XHCI: Port connect
  XHCI->>Dev: Reset/Enum → 0x12B0
```

### Zielsignale / Schritte (rekonstruiert)

| Schritt | Signal / Kommando | Wer | Status live |
|---------|-------------------|-----|-------------|
| A | CC Attach, Orientation | PHY/HPM | **OK** (`PlugOrientation=1`) |
| B | PD Contract + Discover Identity | PD SOP | **OK** (VDOs, PID 0x7700) |
| C | Host Data Role = DFP/Host | HPM | **OK** (`DataRole=Host`) |
| D | USB2/3 **Provision** | HPM/IOPort | **OK** |
| E | Gerät: USB Device Controller an, Pull-up / Connect | **Ziel (AP/iBoot/USB)** | **fehlt sichtbar** |
| F | Optional PD3 **Enter_USB** (USB3/USB4-Pfade) | PD | **nicht beobachtet**; für HS-USB2 oft entbehrlich **HYPOTHESE** |
| G | Type-C Mux: USB2-Paar durchleiten; SS nur wenn USB3 | PHY (`AppleTypeCPhy*`) | Host Ready; kein Connect |
| H | `TransportsActive` += USB2/USB3 | IOPort | **nein** |
| I | XHCI ConnectCount≥1 → `IOUSBHostDevice` | XHCI | **nein** |

**HPMLib-Hinweis (Userspace-Plugin):** Strings `Forcing CIO + USB2 failed` / `forceATCRTUpdateModeCIO` — Retimer/ATC-Update-Pfade, **kein** Beleg dass sie den HomePod-Gate öffnen. **BELEGT** (String); Wirkung hier **UNBEKANNT**.

### Alt-Mode / Mux — Abgrenzung

- **USB2:** läuft über CC-Entscheidung + **D+/D−** im Kabel; klassischer HS-Gadget. Kein SVID-EnterMode nötig.  
- **USB3:** braucht oft SS-Lane-Mux/Routing; live ist USB3 ebenfalls provisioniert aber `Active=No` — konsistent mit „kein Device-Connect“, nicht mit fehlendem DP-Alt-Mode.  
- **CIO/DisplayPort** in `TransportsSupported`: Capabilities des Ports, live **nicht** provisioniert/active.

## 5. Gemeinsame Ursache Finder + `0x0606`

| Symptom | Ursache |
|---------|---------|
| Nicht im Finder | kein Mux-Device ohne USB-Enum |
| `0x0606` ACK ohne Effekt | Action läuft auf **UVDM/CC**, setzt keinen USB2/3-**Active**-Transport |

Beide enden am **Transport-Gate Schritt E→H**.

## 6. Was als Nächstes erlaubt ist (ohne Perform)

| Prio | Aktion | Erfolg |
|------|--------|--------|
| 1 | Anderes **Datenkabel** / anderer Port; Watch `TransportsActive` + XHCI ConnectCount | USB2/3 Active |
| 2 | Kontrast: iPhone/Stick am **selben** Port → Dump `TransportsActive` | Host-Pfad verifizieren |
| 3 | Power-Cycle Pod bei Datenkabel | Device enable USB gadget |
| 4 | Bei USB Active: nur beobachten (`idevice_id`, PID) | `0x12B0` / Finder |

**Keine** weiteren UVDM-Perform-Actions, bis ein Messpunkt USB2/3 in `TransportsActive` zeigt oder widerlegt.

## Artefakte

```
artifacts/transport_gate_phase43/
  logs/ioreg_Port_USB_C_1_full_live.txt
  logs/ioreg_Port_USB_C_2_full_live.txt
  logs/comparison.json
  logs/AppleHPMLib_usb_related.txt
docs/TRANSPORT_GATE_PHASE43.md
```
