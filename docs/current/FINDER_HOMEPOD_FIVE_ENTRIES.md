# Finder: fünf „HomePod“-Einträge — Analyse

**Messzeit:** 2026-07-24 ~21:37–21:40 CEST  
**Evidence:** `evidence/runs/20260724_213755_finder_homepod_entries/`  
**Labels:** **BELEGT** · **WAHRSCHEINLICH** · **HYPOTHESE**

---

## Kurzfazit

Die fünf Anzeigen sind **keine** fünf physischen Geräte und **kein** Recovery/Restore/DFU.  
Es ist **ein** HomePod mini im **BootedOS** (`0x12B0`), der über **mehrere Discovery-Oberflächen** parallel unter dem Namen „HomePod“ sichtbar wird — plus ggf. Forschungsordner mit ähnlichem Namen in Recents (andere exakte Namen).

---

## 1. Art der Einträge (Gerät / Netz / Favorit / Volume)

| Typ | Befund |
|-----|--------|
| Gemountetes Volume „HomePod“ | **Nein** — `/Volumes` nur `Macintosh HD` **BELEGT** |
| Alias/Favoriten-Server „HomePod“ | SharedFileList-Hits leer **BELEGT** |
| Forschungsordner in FXRecentFolders | ja, aber Namen ≠ exakt „HomePod“ (z. B. `HomePod_Recovery_Research`) **BELEGT** |
| Echte Discovery-Oberflächen namens HomePod | **5** (USB + CoreDevice + 2× Companion-NCM + mDNS-Host) **BELEGT** |

---

## 2–4. Ausgeführte Checks (Rohdaten im Evidence-Run)

| Befehl | Ergebnis |
|--------|----------|
| `system_profiler SPUSBDataType` | **0 Bytes** (Host-Tool-Negativ, wie zuvor) |
| `system_profiler SPAirPlayDataType` | **0 Bytes** |
| `ioreg` USB | **1×** Apple `idProduct=0x12B0` „HomePod“ |
| `dns-sd -B _airplay._tcp` | <DEVICE_NAME>, Samuel, MacBook — **kein** Instanzname „HomePod“ |
| `dns-sd -B _hap._tcp` | leer in diesem Lauf (Timeout/keine Adds) |
| `dns-sd -B _companion-link._tcp` | **HomePod** auf **if 20 und 21** |
| `networksetup -listallhardwareports` | Wi‑Fi/TB/…; NCM erscheint als `en12`/`en13` via `ifconfig` |
| `mount` / `diskutil list` | kein HomePod-Volume |
| `defaults read com.apple.finder` | Sidebar an; `iOSDevicesExcludedFromSidebar = ()`; Recent-Ordner mit HomePod-* Namen |

---

## 5–6. Die fünf „HomePod“-Oberflächen (Zuordnung)

| # | Art | Name / Pfad | Interface / ID | Recovery/DFU? |
|---|-----|-------------|----------------|---------------|
| **1** | USB-Gerät (Locations / MobileDevice) | USB Product „HomePod“ | `0x12B0` · Serial `<REDACTED_DEVICE_ID>` | **Nein** — BootedOS |
| **2** | CoreDevice | `HomePod` / `HomePod.coredevice.local` | UUID `BE5777EF-…` · connected (no DDI) | **Nein** |
| **3** | Bonjour Companion | `HomePod._companion-link._tcp` | **ifindex 20 = en12** (USB-NCM) | **Nein** |
| **4** | Bonjour Companion (Duplikat) | dieselbe Instanz | **ifindex 21 = en13** (USB-NCM) | **Nein** |
| **5** | mDNS-Hostname | `HomePod.local:49153` | Resolve über Companion; `rpMd=AudioAccessory5,1` | **Nein** |

**Warum fünf?** Ein Gerät, **fünf Sichtbarkeiten**: USB-Mux-Name + CoreDevice-Name + Companion doppelt über Dual-NCM (`en12`/`en13`) + Hostname `HomePod.local`.  
Finder/AMPDevices kann daraus **mehrere Sidebar-/Locations-Zeilen** speisen (bekanntes Muster, siehe auch `docs/FINDER_DOUBLE_HOMEPOD.md`) — **WAHRSCHEINLICH** für die UI-Vervielfachung.

Zusätzlich (nicht exakt „HomePod“): Recent-Ordner  
`HomePod_Audio_Research_Working`, `HomePod_Recovery_Research`, `homepod_*` — **lokale Ordner**, keine Geräte.

---

## 7. Recovery / Restore / DFU?

| Check | Ergebnis | Label |
|-------|----------|--------|
| USB PID | **`0x12B0`** BootedOS | **BELEGT** |
| `0x1281` / `0x12AC` / `0x1227` | nicht vorhanden | **BELEGT** |
| `irecovery -q` | Unable to connect | **BELEGT** |
| `idevice_id` | `<REDACTED_DEVICE_ID>` | **BELEGT** |
| CoreDevice | connected, booted-Familie | **BELEGT** |
| Companion TXT | `rpMd=AudioAccessory5,1` (Darwin-Companion) | **BELEGT** |

→ **Kein** Hinweis auf Recovery, RestoreOS oder SecureROM-DFU.

---

## 8. Nicht verwechseln

| Name im Netz | Was es ist |
|--------------|------------|
| **<DEVICE_NAME>** (`_airplay` / `_raop`) | anderes AirPlay-Ziel (historisch oft Apple‑TV) — **nicht** der USB-HomePod-Name |
| **Samuel** | weiteres AirPlay-Gerät |
| Dual-NCM `en12`/`en13` | **ein** Pod, zwei USB-Ethernet-Ifaces → doppelte Bonjour-Adds |

---

## Zielantwort

Die fünf Einträge sind **Finder-/Discovery-Artefakte um ein einziges BootedOS-Gerät**, nicht fünf HomePods und nicht Recovery/DFU.  
Maßgeblich: **USB `0x12B0` + CoreDevice + Companion auf en12 und en13 + `HomePod.local`**.

*Evidence: `evidence/runs/20260724_213755_finder_homepod_entries/`*
