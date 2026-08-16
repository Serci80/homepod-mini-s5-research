# USB / Recovery Command Report

**Zeitpunkt:** 2026-07-22 16:40 CEST  
**Host:** MacBook-Air-von-<USER>-2.local  
**Rohdaten:** `logs/hboot013_cmd_20260722_163946/`

---

## Kurzfazit

| Aussage | Status |
|---------|--------|
| HomePod am Mac-USB sichtbar | **JA** (IORegistry) |
| Zustand | **BootedOS** — `idProduct 0x12B0` |
| Recovery / DFU (irecovery) | **NEIN** — kein Connect |
| `idevice_id` / `idevicerestore` | **nicht installiert** |
| Erase-Restore / `--dfu` | **nicht ausgeführt** (destruktiv / Tool fehlt) |

---

## Befehlsergebnisse

### 1. `idevice_id -l`
**SKIP** — `libimobiledevice` / `idevice_id` nicht im PATH.  
Homebrew: `libimobiledevice` **Not installed** (nur `libimobiledevice-glue`, `libirecovery`).

### 2. `irecovery -q`
```
ERROR: Unable to connect to device
```
→ Kein Gerät in Recovery/DFU. Konsistent mit BootedOS `0x12B0`.

### 3. `irecovery -s`
Nicht sinnvoll batch-fähig (interaktive Shell). Kein Recovery-Gerät → keine Session.

### 4. `irecovery -n`
```
ERROR: Unable to connect to device
```
→ Kein Effekt (kein Recovery-Gerät).

### 5. `idevicerestore -d`
**SKIP** — `idevicerestore` nicht installiert.

### 6. `idevicerestore -d -e --latest`
**NICHT AUSGEFÜHRT** — voller Erase-Restore. Tool fehlt; zusätzlich destruktiv. Nur mit expliziter Freigabe + installiertem Tool.

### 7. `idevicerestore -d --dfu`
**SKIP** — Tool fehlt. (Schalter in offiziellen Builds oft undokumentiert.)

### 8. `system_profiler SPUSBDataType`
Ausgabe hier **0 Bytes** (Tool lieferte leer). USB-Zustand daher über **ioreg** erfasst.  
Dateien `usb_before.txt` / `usb_after.txt` sind deshalb leer — Inhalt sinnvoll aus `usb_ioreg.txt`.

### 9–10. `ioreg -p IOUSB` (+ Apple/HomePod-Filter)

**HomePod gefunden:**

| Feld | Wert |
|------|------|
| Product | HomePod |
| Vendor | Apple Inc. |
| `idVendor` | `0x05AC` (1452) |
| `idProduct` | **`0x12B0`** (4784) = **BootedOS** |
| Serial / UDID | `<YOUR_UDID>` |
| `bcdDevice` | 1281 (`0x0501`) |
| `UsbPowerSinkAllocation` | **500** mA |
| `bNumConfigurations` | 1 |
| Driver-Klasse | `IOUSBHostDevice` / `AppleUSBHostiOSDevice` |

Kein Eintrag `0x1281` / `0x12AC` / `0x1227` in diesem Snapshot.

### 11. `log stream` (usbd, ~8 s Sample)
Nur Filter-Header, keine Events im kurzen Fenster. Dauerhaftes Streamen nicht sinnvoll für Report-Batch.

### 12. `log show --last 10m` (usbd)
Kommando in dieser Shell fehlgeschlagen (`log: too many arguments` / Parsing). Nachziehbar manuell:
```bash
log show --last 10m --predicate 'process == "usbd"' --info
```

---

## Zustandsinterpretation

```
HomePod USB am Mac
        │
        ▼
   PID 0x12B0  →  BootedOS (normal / Host-attached)
        │
        ├─ irecovery: kein Ziel  (kein Recovery/DFU)
        ├─ Sink-Allocation 500 mA  (typisch Mac-USB-Host → Orange-Pfad möglich)
        └─ RP2350 / PIO-USB: in diesem Capture nicht als separates Gerät ausgewertet
```

Vergleich kanonische Referenz (`H-BOOT-004`):

| PID | Bedeutung | Jetzt |
|-----|-----------|--------|
| `0x12B0` | BootedOS | **aktiv** |
| `0x1281` | Recovery | nein |
| `0x12AC` | RestoreOS | nein |
| `0x1227` | SecureROM DFU | nein |

---

## Was bewusst nicht lief

1. **`idevicerestore -d -e --latest`** — wipe/restore  
2. Interaktive **`irecovery -s`**-Session  
3. Endloses **`log stream`**

Zum Nachrüsten der fehlenden CLI:
```bash
brew install libimobiledevice idevicerestore
```

---

## Dateien

| Datei | Inhalt |
|-------|--------|
| `02_irecovery_q.txt` | irecovery -q |
| `04_irecovery_n.txt` | irecovery -n |
| `usb_ioreg.txt` / `09_ioreg_full.txt` | volles IOUSB |
| `10_ioreg_apple_filter.txt` | gefiltert (u. a. HomePod-Zeilen) |
| `01_idevice_id.txt` | SKIP-Hinweis |
| `05_idevicerestore.txt` | SKIP-Hinweis |
