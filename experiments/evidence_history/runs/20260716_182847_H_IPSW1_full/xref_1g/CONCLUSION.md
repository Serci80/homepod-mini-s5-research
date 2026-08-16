# H-IPSW-1g — Kernel: `HostAttached` / `HasWiredEthernetLinkActive` Zuordnung

**Stand:** 2026-07-16  
**Methode:** String-Fenster in `kernelcache_decompressed.strings.txt` (+ IOKit-Bundle-IDs).  
`ipsw kernel dec` auf IM4P-KC: ASN.1-Parse fehlgeschlagen; Extrakt `kernelcache.release.b520` kein gültiges Mach-O für `ipsw`.

## ✔ `HostAttached` → AppleUSBDeviceNCM

| | |
|--|--|
| Klasse/Cluster | `AppleUSBDeviceNCMControl` / `AppleUSBDeviceNCMData` / `…PrivateEthernetInterface` |
| Bundle | `com.apple.driver.AppleUSBDeviceNCM` → `AppleUSBDeviceNCM.kext` |
| Nachbarn | `kIOUSBDeviceInterfaceMessageTypeWasActivated/Deactivated`, `Link Up`/`Link Down`, `updateLinkState`, `HostAttached` |
| Bedeutung | **Device-Mode-NCM** (Pod als USB-Device mit NCM zum Host) publiziert Host-Attach-/Link-Zustand |

Passt zur Live-Matrix: Mac-USB → NCM up → Gate; Power-only → NCM weg.

## ⚠ `HasWiredEthernetLinkActive` ≠ NCM-HostAttached

| | |
|--|--|
| Cluster | `IOPMPowerSource`-Umfeld: `BatteryPowered`, `ExternalPowerConnected`, dann `HasWiredEthernetLinkActive` |
| Nachbarn | TimeSync/gPTP (`IOTimeSync*`, `HasEthernetHardwareTimestamping`) |
| Bedeutung | Power-/TimeSync-Capability, **nicht** derselbe String-Cluster wie NCM-`HostAttached` |

Gleichsetzung mit NWPath/`isUsingWiredEthernet` bleibt **unbewiesen**.

## iBoot DFU-Strings
iBSS/iBEC Extracts: praktisch keine Consumer-DFU-Literale (nur Fragment `Dfup`) — stützt H-DFU-4 Negativ.

## Desk-DFU
USB-Bus-Scan: **kein** Apple-DFU/`0x1227`-Gerät → Desk-Regression **BLOCKED**.

## Gate-Kette (geschärft)

```
Mac USB enum → AppleUSBDeviceNCM (HostAttached / Link Up)
  → (? ifnet / NWPath .wiredEthernet)
  → mediaremoted isUsingWiredEthernet
  → (? Policy) → RTSP :7000 ABSENT
```
