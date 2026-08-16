# REPORT – HOMEPOD-DFUUSB-002 (PRE-RUN / vor Ausführung)

**Dokumentklasse:** PRE-RUN — Planung und erwartete Payloads **vor** dem ausgeführten Lauf.  
**Kanonischer Nachfolger (ausgeführt):** [`../current/REPORT_HOMEPOD_DFUUSB_002.md`](../current/REPORT_HOMEPOD_DFUUSB_002.md)

**Status:** Implementiert + Monitor bereit — **Perform noch nicht ausgeführt** in dieser Session.  
**Datum:** 2026-08-05

## Fakten (Ausgangslage)

| Fakt | Wert | Label |
|------|------|--------|
| Action List enthält | **0x0606** (DFU USB) | **BELEGT** (Operator) |
| Action Info 0x0606 | ACK, Payload **`0x01820000`** | **BELEGT** (Operator) |
| 0x0106 DFU/Hold | bereits Perform ACK; LED aus; **keine** USB-Enum | **BELEGT** |
| 0x4606 | nicht in Liste; zuvor NAK | **BELEGT** |

## Exakte Perform-Payload (geplant)

Ableitung aus bestehendem macvdmtool-Muster (`serial` / `debugusb`):

```
packed = (action_info_payload & 0xffff0000) | 0x0606
       = (0x01820000 & 0xffff0000) | 0x0606
       = 0x01820606
```

**Einziger Perform-Versuch sendet genau:**

| Index | 32-Bit-Wort | Bedeutung |
|-------|-------------|-----------|
| [0] | **`0x05ac8012`** | Perform Action (Command `0x12`) |
| [1] | **`0x01820606`** | gepackt: Info-Hi `0x0182` + Action **`0x0606`** |

```
VDM = { 0x05ac8012, 0x01820606 }
```

**Vergleichsmuster (Fakt im Code):**

| Befehl | Action | Info-Stil | Perform-Wörter |
|--------|--------|-----------|----------------|
| `serial` | 0x0306 | 0x0184… | `{0x05ac8012, 0x01840306}` |
| `debugusb` | 0x4606 | (historisch) | `{0x05ac8012, 0x01824606}` |
| `dfu` (0x0106) | 0x0106 | 0x8001… | `{0x05ac8012, 0x00000106, 0x80010000}` — **anderes** 3-Wort-Format |
| **`dfuusb` (neu)** | 0x0606 | **0x01820000** | **`{0x05ac8012, 0x01820606}`** |

**STARKE INFERENZ:** 0x0606 nutzt das 2-Wort-Packing wie UART/Debug-USB, nicht das 3-Wort-`dfu`-Format, weil Action Info `0x0182….` liefert (nicht `0x800…..`).

Zur Laufzeit baut `dfuusb` das zweite Wort **aus dem frischen Action-Info-ACK** (nicht hardcodiert), erwartet aber bei unverändertem Gerät weiterhin `0x01820606`.

## CLI-Verhalten `sudo ./macvdmtool dfuusb`

1. Get Action List `0x10` → Abbruch, wenn kein ACK oder **0x0606 fehlt**  
2. Get Action Info `0x11` / `0x0606` → Abbruch ohne ACK + Payload  
3. Payload-Konstruktion + vollständige Ausgabe der Perform-Wörter  
4. **Genau ein** `DoVDMEx` Perform `0x12`  
5. ACK/NAK/BUSY vollständig protokollieren  

Kein `0x4606`. Kein zweiter Perform-Versuch.

## USB-Monitor (parallel starten)

```bash
chmod +x /Users/<USER>/Desktop/HomePod_Recovery_Research/scripts/usb_pid_monitor_dfuusb002.sh
# Terminal A — vor dfuusb:
OUT_DIR=.../artifacts/dfuusb_002 \
  ./scripts/usb_pid_monitor_dfuusb002.sh 1 180

# Terminal B:
cd /Users/<USER>/Desktop/macvdmtool && make && sudo ./macvdmtool dfuusb
```

Watchlist: **0x1227**, **0x1281**, **0x12ac**, **0x12b0**, plus jedes neue Apple-`IOUSBHostDevice` (VID 0x05AC).

## Build

```bash
cd /Users/<USER>/Desktop/macvdmtool && make
```

## Hypothesen (nicht als Fakt)

- 0x0606 könnte USB-Device-Mode exponieren, wo 0x0106 nur „Hold/DFU-Flag“ ohne Gadget setzte.  
- Nach Erfolg könnte ein PID erscheinen oder weiterhin nur CC/UVDM — offen bis Messung.

## Operator-Checkliste vor Start

- [ ] USB-Monitor läuft  
- [ ] Bericht gelesen: Payload = `{0x05ac8012, 0x01820606}`  
- [ ] Einmal `dfuusb`, Output speichern  
- [ ] Kein weiteres Perform ohne Auswertung
