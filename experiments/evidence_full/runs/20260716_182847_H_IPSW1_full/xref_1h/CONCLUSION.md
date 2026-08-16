# H-IPSW-1h — NCM → NWPath / HostAttached-Schichten

**Stand:** 2026-07-16  
**Artefakte:** `xref_1h/extract/{Network,SystemConfiguration,liblockdown.dylib,TimeSync}` + `ipsw dyld str`

## ✔ bestätigt

### A) `wiredEthernet` = Network.framework InterfaceType
| | |
|--|--|
| String | `wiredEthernet` in **Network** |
| Swift | `Network.NWInterface.InterfaceType.wiredEthernet` (Mangling in libobjc) |
| Enum-Nachbarn | `other`, `wifi`, `cellular`, `wiredEthernet`, `loopback` |
| API | `NWPath` / `NWPathEvaluator` / `nw_path_monitor_create_for_ethernet_channel` |

Passt zu **1b**: `MRDNetworkMonitor` nutzt `NWPathMonitor` + `.wiredEthernet`.

### B) `HasWiredEthernetLinkActive` = TimeSync (nicht Gate)
| | |
|--|--|
| Image | **TimeSync** |
| Key | `_TSHasWiredEthernetLinkActiveKey` |
| Sibling | `_TSHasEthernetHardwareTimestampingKey`, `_TSHasWiFiHardwareTimestampingKey` |

✔ bestätigt 1g: Power/gPTP-Capability, **nicht** RTSP-Policy-Input.

### C) Userspace-`HostAttached` = Lockdown (parallel zu Kernel-NCM)
| | |
|--|--|
| Image | **liblockdown.dylib** |
| Keys | `_kLockdownHostAttachedKey`, Strings `HostAttached` / `TrustedHostAttached` |
| Notification | `_kLockdownNotificationTrustedHostAttached` (Symbol-Name in LLVM-Stubs) |

`mediaremoted` enthält **keine** HostAttached/Lockdown-Literale in Strings → Gate-Kandidat bleibt NWPath, nicht Lockdown-Key.

### D) SystemConfiguration
Kein `HostAttached` / `wiredEthernet` / NCM in Extract-Strings (0 Hits).

## Geschärfte Kette

```
Mac USB → AppleUSBDeviceNCM (Kernel HostAttached / Link Up)     [1g]
       → ifnet (Ethernet/NCM)
       → Network.NWInterface.InterfaceType.wiredEthernet          [1h]
       → MRDNetworkMonitor.isUsingWiredEthernet                   [1b]
       → (? GroupSession/Policy) → RTSP :7000 ABSENT

Parallel (nicht gleichsetzen):
  lockdown HostAttached / TrustedHostAttached                     [1h]
  TimeSync HasWiredEthernetLinkActive                             [1h≠Gate]
```

## Labels
| Aussage | Label |
|---------|-------|
| NWPath `wiredEthernet` speist Monitor-API | ✔ |
| TimeSync-Key steuert AirPlay | ❌ |
| Lockdown-HostAttached ≡ RTSP-Gate | ❌ (G5 bereits; mediaremoted ohne Literal) |
| NCM-ifnet → InterfaceType.wiredEthernet | ⚠ wahrscheinlich, kein Direkt-Xref im Code |

## Leitfrage usbliter8
Unverändert orthogonal. DFU/`0x1227` weiter BLOCKED.
