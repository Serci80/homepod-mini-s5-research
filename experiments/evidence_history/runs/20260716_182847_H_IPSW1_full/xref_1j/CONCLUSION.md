# H-IPSW-1j — Receiver-Entry + NetworkMonitor-Path + airplayd-Rolle

**Stand:** 2026-07-16  
**Artefakte:** `xref_1j/` (LaunchDaemons, `tvairplayd`, `AirPlayReceiverKit`, nm/Swift-Imports)

## ✔ 1) HomePod-Receiver-Entry = `tvairplayd` → AirPlayReceiverKit

| | |
|--|--|
| Daemon | `/usr/libexec/tvairplayd` (~77 KB Stub) |
| Launch | `KeepAlive` + `RunAtLoad` + `LimitLoadToHardware` AudioAccessory* |
| MachServices | `com.apple.airplay.receiver.*` |
| Links | **AirPlayReceiverKit**, Foundation, **Network** |
| Start-API | `-[… startReceiverServerWithSupportedRenderingModes:]` → Kit `_startReceiverServerWithSupportedModesMask:` |
| `listeningPort` | in Kit + AirPlayReceiver (Implementierung tiefer im Receiver-Stack) |

## ✔ 2) `airplayd` ≠ RTSP-Receiver (schon angedeutet, hier geschärft)

| | |
|--|--|
| Launch | `KeepAlive=false`, `RunAtLoad=false` |
| Trigger | IOKit USB **Host**-Match `idVendor=0x05AC`, `idProduct=0x12AD` / `0x12AE` |
| Rolle | Client/Browser/Advertiser-Seite (APBrowser-*, APAdvertiser-*) |
| Relevanz Mac-USB-Gate | **niedrig** für `:7000`-Listener (Mac hängt als Host am Pod-Device, nicht als 0x12AD-Device am Pod-Host) |

## ✔ 3) `MRDNetworkMonitor` Path-Logik = Swift Network

Ohne IMP-Disasm belegbar über **Import-Symbole** in `mediaremoted`:

| Symbol | Bedeutung |
|--------|-----------|
| `NWPathMonitor.init/start/cancel/currentPath` | Path-Monitoring |
| `NWPath.usesInterfaceType(_:)` | Typ-Check |
| `NWInterface.InterfaceType.wiredEthernet` | Wired |
| `NWInterface.InterfaceType.wifi` | Wi‑Fi |

Swift-Reflstr enthält Feld `wired`. ObjC-Getter `isUsingWiredEthernet` ist Fassade über diesen Path.

Path-Update-Closure selbst: weiter ❓ (Swift, kein Methname) — funktional aber ✔ an NWPath gebunden.

## ⚠ Gate-Lage (aktualisiert)

```
tvairplayd (always) → AirPlayReceiverKit.startReceiverServer…
  → AirPlayReceiver listeningPort / RTSP
       ↑
  Policy ❓ (Browse/flags/RTSP) — NICHT airplayd-USB-Launch
       ↑
  NCM → InterfaceType.wiredEthernet → MRDNetworkMonitor  [Sensor ✔, Consumer ❓ 1i]
```

## ❌ widerlegt / verworfen
- Gleichsetzung „audioOS-airplayd steuert Mac-USB-RTSP-Gate“ als Haupthebel  
- Necessity von ObjC-IMP-Disasm für „Monitor nutzt NWPath.wiredEthernet“ — Imports reichen

## Leitfrage usbliter8
Unverändert orthogonal; DFU weiter BLOCKED.
