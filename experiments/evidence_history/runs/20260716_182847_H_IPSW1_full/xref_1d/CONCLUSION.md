# H-IPSW-1d — NetTransport / ConnectedOverUSB / Gate-Lage

**Stand:** 2026-07-16  
**Basis:** `20260716_182847_H_IPSW1_full` Strings + Symbole (`xref_1d/`)

## ✔ bestätigt

| Fund | Ort | Bedeutung |
|------|-----|-----------|
| `NetTransportType` Param | `APReceiverRequestProcessorAirPlayCreate(...)` | Session bekommt expliziten Transport-Typ |
| Log-Paar | `"direct wired link on %@"` / `"P2P WiFi on %s"` | Transport-Unterscheidung im HTTP-Handler |
| `IsWiredLink` Property | `_kAPReceiverUIControllerProperty_IsWiredLink` | UI/Renderer-Flag (siehe 1c) |
| `ConnectedOverUSB` | AirPlayReceiver String-Cluster | Steht in **Accessory-/Pairing-Flag-Liste** (neben `BLEPaired`, `UserConnected`, `DevFused`, …) |
| Kernel | `HasWiredEthernetLinkActive`, `HostAttached`, `UsbPowerSink*` | I/O-/Power-Literale (bereits 1a) |
| `isUsingWiredEthernet` | `mediaremoted` + `MRDNetworkMonitor` | unverändert 1b |

## ⚠ Einordnung `ConnectedOverUSB`
- Kontext ist **Feature-/Pairing-Bitfeld** (AirPods/Accessory-Stil), nicht bewiesener RTSP-Gate-Hebel.
- Semantisch interessant für „Gerät hängt am USB“, aber **kein** Beleg dass Browse/`listeningPort` davon abhängt.

## ❓ offen
- Enum-Werte von `NetTransportType` (USB-NCM vs. Ethernet vs. Wi‑Fi) — keine klaren `kNetTransportUSB*`-Literale in den String-Extracts.
- Ob `HasWiredEthernetLinkActive` (Kernel) → `NWPath.wiredEthernet` → `isUsingWiredEthernet` eine durchgängige Kette ist (I/O Kit → Network.framework → mediaremoted).
- Caller `setIsWiredLink:` weiter unzuverlässig per dyld-xref.

## ❌ widerlegt / nicht gestützt
- `ConnectedOverUSB` als direkter RTSP-Enable-Schalter — **nicht** aus String-Lage ableitbar.
- Gate sitzt in AirPlayReceiver allein — bleibt ⚠ stromaufwärts (`mediaremoted` / NWPath).

## Leitfrage usbliter8
Unverändert orthogonal: Consumer-Gate-RE ≠ DFU. Blocker bleibt fehlendes `0x1227`.
