# HOST_ENUM_PROBE_001 — RP2350-PiZero Minimal USB-Host-Enumerator

**Datum:** 2026-08-10  
**Hardware:** Waveshare RP2350-PiZero (RP2350B, 16 MB)  
**Ziel:** Nur Standard-USB-2.0-Host-Enumeration über PIO-USB (Device Descriptor lesen).  
**Nicht getan:** HomePod anschließen, Flash erzwingen, DFU/VDM/Exploit/Payload.

Labels: **FAKT** = aus Source/Schematic · **INFERENZ** = abgeleitet

---

## 0. Kurzfazit

| Aussage | Label |
|---------|--------|
| Separates Target `host_enum_probe` gebaut, **ohne** `exploit.c` | **FAKT** |
| USBLITER8-Hauptcode nicht für Exploit-Zwecke geändert | **FAKT** |
| D+ = **GP6**, D− = **GP7** | **FAKT** (Board-cmake + Build-Define) |
| UF2 v0.2 (CDC + Heartbeat) bereit | **FAKT** |
| HomePod-Test / Verdrahtung live | **noch nicht** |

### CDC-Fix v0.2 (Hardware-Symptom: `screen` terminiert sofort)

Ursache (INFERENZ aus Code): v0.1 nutzte Multicore-`usb.c` + blockierendes `wait_for_device` ohne `tud_task()`/`alive`-Heartbeat → CDC wirkte tot / konnte bei Alarm-Pool-Konflikt mit TinyUSB disconnecten.

v0.2:
- Single-Core: `bus_init(..., skip_alarm_pool=true)`
- Main-Loop: `tud_task()` + `pio_usb_host_frame()` ~1 ms + `alive` alle 2 s
- `bus_idle_hook()` hält CDC auch in `bus_control_xfer`/`bus_reset` am Leben
- `PICO_STDIO_USB_RESET_ON_BAUD_CHANGE=0`
- Kein `usb.c` / `led.c` / Multicore-Host-Task mehr im Link

---

## 1. Verwendete / geänderte Dateien

### Neu (separates Target)

| Pfad |
|------|
| `/Users/<USER>/Desktop/usbliter8/host_enum_probe/CMakeLists.txt` |
| `/Users/<USER>/Desktop/usbliter8/host_enum_probe/main.c` |
| Build: `/Users/<USER>/Desktop/usbliter8/build_host_enum_probe/` |
| Kopie: `artifacts/host_enum_probe_001/host_enum_probe.uf2` |

### Wiederverwendet

| Pfad | Rolle |
|------|--------|
| `boards/waveshare_rp2350_pizero.cmake` | `PIO_USB_DP_PIN_DEFAULT=6`, `BOARD_NAME` |
| `bus.c` / `bus.h` | PIO-Host + `bus_idle_hook` für CDC |
| `pio_usb/` | Pico-PIO-USB Host |

### Nicht eingebunden

`exploit.c`, `usb.c` (Multicore), Vendor-Requests, Apple-VDMs, DFU.

---

## 2. Bestätigte Pinbelegung (aus Source)

**Quelle 1 — Boardprofil (FAKT):**

```cmake
# boards/waveshare_rp2350_pizero.cmake
PIO_USB_DP_PIN_DEFAULT=6
# Kommentar im File: D+=GP6, D-=GP7 (adjacent)
```

**Quelle 2 — PIO-USB-Default (FAKT):**  
`pio_usb_configuration.h`: Pinout `PIO_USB_PINOUT_DPDM` → **DM = DP+1**.

**Quelle 3 — Build-Define (FAKT):**  
`build_host_enum_probe/.../DependInfo.cmake`: `PIO_USB_DP_PIN_DEFAULT=6`.

| Signal | GPIO | Label |
|--------|------|--------|
| **D+** | **GP6** | **FAKT** |
| **D−** | **GP7** | **FAKT** |
| **GND** | System-GND (gemeinsam mit Board) | **FAKT** (Schematic `PIZERO_USB_HOST_WIRING_001`) |

Onboard-Pfad: PIO-USB-C-Buchse **J4** → Serie **27 Ω** → GP6/GP7 (`docs/PIZERO_USB_HOST_WIRING_001.md`).

---

## 3. Benötigte Widerstände / Beschaltung

### Bereits auf dem PiZero (FAKT, Schematic)

| Element | Wert / Rolle |
|---------|----------------|
| Serie D+/D− | **≈27 Ω** auf dem Board zum PIO-Port |
| GPIO Pull-downs | PIO-USB-Stack setzt Pull-downs auf DP/DM (Host Idle) |
| CC1/CC2 an J4 | **Rd ≈5,1 kΩ** nach GND → Buchse ist **UFP/Device**, **kein** USB-C-Host |

### Für HomePod zwingend extern (FAKT/INFERENZ aus Wiring-Doc)

| Bedarf | Warum |
|--------|--------|
| **Getrennte VBUS-Versorgung** des HomePod | HomePod braucht Source/PD; Pico darf keine zweite VBUS-Quelle ungeprüft auf dieselbe Schiene legen |
| **CC am HomePod = Rp/PD-Source** | PiZero-PIO-CC ist Rd — spez-widrig für Host |
| **Nur D+/D−/GND** vom Pico zum HomePod-Datenpfad | VBUS/CC vom Pico-PIO **nicht** durchschleifen |
| Kein zusätzlicher Serie-R nötig, wenn J4 genutzt wird | 27 Ω schon onboard |

**Direkter USB-C-Stecker PiZero-PIO ↔ HomePod reicht nicht** (CC=Rd, gemeinsame VBUS-Schiene) — siehe `PIZERO_USB_HOST_WIRING_001`.

---

## 4. Exakte Verdrahtung Pico ↔ HomePod (Soll, noch nicht live)

```
Mac USB-C ──► RP2350 Native USB-C (J2)
              │  CDC-Log / UF2 / Board-Power
              │
              ├── PIO D+  GP6 ──► (nur Daten) ──► HomePod D+
              ├── PIO D−  GP7 ──► (nur Daten) ──► HomePod D−
              └── GND ──────────► gemeinsam ───► HomePod GND

HomePod VBUS ◄── EXTERNE Versorgung (PD/Netzteil + Fixture mit Rp/PD)
HomePod CC   ◄── EXTERNE Rp/PD-Source (NICHT PiZero-CC)

PiZero PIO-VBUS ── NC zum HomePod
PiZero PIO-CC   ── nicht als HomePod-CC nutzen
```

**Lab-Regel:** Pico-VBUS und HomePod-VBUS **galvanisch/policy-mäßig getrennt** (keine ungeprüfte Parallelschaltung).

---

## 5. Build-Befehl

```bash
cd /Users/<USER>/Desktop/usbliter8
export PICO_SDK_PATH=/Users/<USER>/Desktop/usbliter8/pico-sdk
cmake -S host_enum_probe -B build_host_enum_probe \
  -DPICO_BOARD=waveshare_rp2350_pizero \
  -DPICO_SDK_PATH="$PICO_SDK_PATH" \
  -DPICOTOOL_FETCH_FROM_GIT_PATH=/Users/<USER>/Desktop/usbliter8/build_rp2350_zero/_deps
cmake --build build_host_enum_probe -j8
```

---

## 6. UF2-Pfad / Name

| Feld | Wert |
|------|------|
| **Build-Ausgabe** | `/Users/<USER>/Desktop/usbliter8/build_host_enum_probe/host_enum_probe.uf2` |
| **Projektkopie** | `artifacts/host_enum_probe_001/host_enum_probe.uf2` |
| **Größe** | 98 304 Bytes |
| **SHA256** | `63087ff8f7d59ae49c8529b3b0a79ea2bd61b272809d59ab2a35d8720afde652` |
| **Version** | 0.2 (CDC + Heartbeat) |
| **Board-Define** | `Waveshare RP2350-PiZero`, `PIO_USB_DP_PIN_DEFAULT=6` |

---

## 7. Flash-Anweisung (nur Pico — noch kein HomePod)

1. BOOT halten → Reset → Volume **`RPI-RP2`** (oder RP2350-Boot).  
2. `host_enum_probe.uf2` auf das Volume kopieren.  
3. Pico startet neu; **Native USB** erneut als CDC (`/dev/cu.usbmodem*` o. ä.).  
4. HomePod **erst nach gemeinsamer Freigabe** und korrekter Fixture verdrahten.

---

## 8. Log anzeigen

```bash
screen /dev/cu.usbmodem101 115200
# oder (oft robuster auf macOS):
cat /dev/cu.usbmodem101
```

Erwartung **ohne** HomePod: Banner + `waiting for device...` + `alive` alle ~2 s.

---

## 9. Erwartete Beispielausgabe

### Ohne Device (CDC-Stabilität)

```
HOST_ENUM_PROBE_001
RP2350B PIO USB HOST
DP=GP6 DM=GP7
waiting for device...
alive
alive
```

### Erfolg mit Device (schematisch)

```
ATTACH detected
Device connected
speed=FS
GET_DESCRIPTOR(Device) ...
  idVendor=0x05AC
ENUM RESULT: SUCCESS
```

### Fehlerbeispiel

```
ATTACH detected
BUS RESET end + recovery
OPEN EP0(max=8) OK (addr=0)
GET_DESCRIPTOR(Device) len=8 ...
GET_DESCRIPTOR(Device,8) FAILED: TIMEOUT EP0 (rc=-2)
```

oder:

```
...
SET_ADDRESS(1) ...
SET_ADDRESS FAILED: ERROR/FAILED (rc=-1)
```

---

## 10. Bekannte elektrische Risiken / offene Punkte

| Punkt | Status |
|-------|--------|
| Gemeinsame VBUS-Schiene Native↔PIO auf dem Board | **FAKT** — HomePod-VBUS **nicht** an PIO-VBUS klemmen |
| PIO-CC = Rd (Device) | **FAKT** — kein spez-konformer USB-C-Host ohne Fixture |
| HomePod braucht oft PD/Source-CC | **INFERENZ**/Lab-Erfahrung — externe Fixture nötig |
| Enumeration ohne gültigen Attach | hängt in `waiting for device...` — erwartet |
| `SET_ADDRESS` Host-seitiges Address-Update | implementiert; Live noch ungetestet |
| Kein Flash/HomePod-Test in diesem Auftrag | **FAKT** |

---

## 11. Firmware-Verhalten (Scope)

| Schritt | Aktion |
|---------|--------|
| 1 | PIO-USB-Host init (GP6/7) |
| 2 | Wait connect |
| 3 | Bus reset + EP0 |
| 4 | `GET_DESCRIPTOR(Device)` 8 → full 18 |
| 5 | `SET_ADDRESS` |
| 6 | optional Configuration / Interface / Endpoint dump |
| **Nie** | Vendor-REQ, Apple-VDM, DFU, Recovery-Force, USBLITER8-Payload |

---

## 12. Nächster Schritt (gemeinsam entscheiden)

1. UF2 auf Pico flashen, CDC-Banner prüfen (`waiting for device...`).  
2. Fixture verdrahten (D+/D−/GND + externe HomePod-Power/CC).  
3. Ersten Enum-Lauf starten — **erst nach Freigabe**.
