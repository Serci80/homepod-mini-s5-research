# REPORT – HOMEPOD-DFUUSB-002

**Status:** Ausgeführt — Perform **ACK**, **keine** USB-Enumeration.  
**Datum:** 2026-08-05 (~18:58)

## Ergebnis (Kurz)

| Schritt | Ergebnis | Label |
|---------|----------|--------|
| Get Action List | ACK, enthält **0x0606** | **BELEGT** |
| Get Action Info 0x0606 | ACK, Payload **`0x01820000`** | **BELEGT** |
| Perform Payload | `{0x05ac8012, 0x01820606}` | **BELEGT** |
| Perform `0x12` | **ACK** (`header 0x05ac8052`) | **BELEGT** |
| USB-Enum 0x1227/1281/12ac/12b0 | **nicht** erschienen | **BELEGT** |
| Apple `IOUSBHostDevice` | **0** während Monitor | **BELEGT** |
| Port-USB-C@1 nach Perform | `TransportsActive=("CC")` nur; USB2/USB3 provisioned, nicht aktiv | **BELEGT** |

**Fazit:** 0x0606 wird vom Gerät akzeptiert, ändert aber den beobachtbaren USB-Datenpfad nicht. Gleiches Muster wie nach 0x0106.

## Gesendete Perform-Wörter

```
VDM = { 0x05ac8012, 0x01820606 }
```

| Index | Wort | Bedeutung |
|-------|------|-----------|
| [0] | `0x05ac8012` | Perform Action |
| [1] | `0x01820606` | `(0x01820000 & 0xffff0000) \| 0x0606` |

## Perform-ACK (Operator-Screenshot)

Empfangen (5 Wörter), Reply type **ACK**, Command ID `0x12`:

```
[0] 0x05ac8052
[1] 0x444c0000
[2] 0x06060000   ← 0x0606 [DFU USB]
[3] 0x00000000
[4] 0x00000000
```

Tool: `Perform result: type=ACK` / `Perform ACK.` / `Exiting DBMa mode... OK`  
Beleg: `artifacts/dfuusb_002/screenshot_perform_ack_185841.png`

## USB-Monitor

| Datei | Beobachtung |
|-------|-------------|
| `usb_monitor_20260805_185652.csv` | nur `NONE` / `no_Apple_IOUSBHostDevice` |
| `usb_monitor_20260805_185731.csv` | nur `NONE` / `no_Apple_IOUSBHostDevice` |

Watchlist-PIDs **0x1227, 0x1281, 0x12ac, 0x12b0** und sonstige Apple-USB-Geräte: **keine Treffer**.

## Portzustand (nach Messung)

- **Port-USB-C@1** (`SOPMfgString=HomePod`): `TransportsProvisioned=("CC","USB3","USB2")`, `TransportsActive=("CC")`
- AppleUVDM unter CC bleibt aktiv
- Kein `IOUSBHostDevice` VID `0x05AC`

## Vorherige Plan-Payload (unverändert bestätigt)

Ableitung war korrekt; Live-Info blieb `0x01820000` → packed `0x01820606`.

## Hypothesen (nicht Fakt)

- 0x0606 setzt nur einen internen Flag/State ohne Host-seitigen USB-Datenlink.
- USB-Datenrolle / Host-Autorisierung bleibt der Blocker (Phase 4.2).
- Weitere Performs ohne neues Gate/neue Erkenntnis: nicht empfohlen.
