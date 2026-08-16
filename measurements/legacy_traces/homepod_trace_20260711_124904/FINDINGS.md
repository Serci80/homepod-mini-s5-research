# HomePod Trace — Auswertung

**Ordner:** `/Users/<USER>/Desktop/homepod_trace_20260711_124904`  
**Before:** 2026-07-11T12:49:07Z  
**After:**  2026-07-11T12:52:58Z  
**STOP:** 14:52:56 lokale Zeit — After-Snapshot + `summary.txt` automatisch erzeugt.

---

## Kurzfazit

Die Apple-Installation war ein **Host-seitiges MobileDevice-/Software-Update**, kein Geräte-Restore und kein USB-Moduswechsel (kein DFU/Recovery).

HomePod blieb die ganze Zeit im normalen USB-Modus (`idProduct=4784` / `0x12b0`).

---

## USB (ioreg) — kein PID-Wechsel

| Feld | Before | After |
|------|--------|-------|
| Product | HomePod | HomePod |
| Serial | `<REDACTED_DEVICE_ID>` | gleich |
| idVendor | 1452 (`0x05AC`) | gleich |
| idProduct | 4784 (`0x12b0`) | gleich |
| locationID | 17825792 (`0x01100000`) | gleich |
| sessionID | 2098513558 | gleich |
| bcdDevice | 1281 | gleich |

**Kein** Wechsel zu Recovery/DFU-PIDs. Live-Polls zeigen durchgehend `HomePod@01100000`.

Hinweis: `system_profiler` lieferte im Daemon-Kontext leere USB-Texte; Identität kommt zuverlässig aus **ioreg**.

---

## Neue Pakete (pkgutil)

Neu nach der Installation:

- `com.apple.pkg.MobileDeviceOnDemand.1940D10`  
  - version `1.0.0.0.1.1772003596`  
  - location: `Library/Apple/`  
  - install-time: unix `1783774268`
- `com.apple.pkg.CoreTypes.1940D10`  
  - gleiche Version/install-time  
  - location: `/`

---

## Framework-Änderung

| Pfad | Before mtime | After mtime |
|------|--------------|-------------|
| `/Library/Apple/.../MobileDevice.framework` | 2025-11-22 | **2026-07-11T14:50:51** |
| `/System/Library/.../MobileDevice.framework` | 2025-11-22 | unverändert |

Das passt zum MobileDeviceOnDemand-Paket.

---

## Prozesse / Timeline (Live-Logs)

| Zeit | Ereignis |
|------|----------|
| 14:49:31 / 14:50:07 | `CoreDeviceService` versucht `tvOS_DDI` zu mounten → **Fehler 12040 / 0xe800010f** (`PersonalizedBundleMissingVariant`) |
| ~14:50:12–17 | `MobileDeviceUpdater` wird frontmost; User klickt Install |
| 14:50:17 | `softwareupdated` startet Foreground-Scan für Client `MobileDeviceUpdater` |
| ~14:50:51 | MobileDevice.framework unter `/Library/Apple` aktualisiert |
| ~14:51 | `usbmuxd` neu gestartet (PID **141 → 56782**) |
| After | `system_installd` CPU **0:00.04 → 0:18.84** (Paketinstallation) |

Kein Beleg für Geräte-Firmware-Restore, DFU oder Recovery-Mode.

---

## Was das für Luna bedeutet

1. Die Installation aktualisierte **Host-Tools** (MobileDevice On Demand), nicht die HomePod-Firmware.
2. Der bekannte DDI-Fehler bleibt: **tvOS_DDI fehlt die audioOS/HomePod-Variante** (`0xe800010f`).
3. USB-Identität von <REDACTED_NAME> war während des Laufs stabil — guter Baseline-Trace.

---

## Dateien

- `summary.txt` — automatisch generiert  
- `before/` / `after/` — Snapshots  
- `live/unified_log_filtered.txt` (~5k Zeilen)  
- `live/unified_log_raw.txt` (~60k Zeilen)  
- `live/usb_poll.txt` / `ioreg_usb_poll.txt` — USB-Timeline  
