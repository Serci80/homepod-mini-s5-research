# UVDM Kernel Architecture

**Quellen:** extrahierte Kexts aus Boot-KC (`artifacts/kernel_extract/`), `ipsw kernel cpp`, live `ioreg`

## Kext-Zuordnung — BELEGT

| Klasse | Kext | Instanzgröße (cpp) |
|--------|------|-------------------|
| `AppleUVDMUserClient` | `com.apple.driver.AppleUVDM` | `0xf0` |
| `AppleUVDMEndpointInterface` | `com.apple.driver.AppleUVDM` | `0x90` |
| `AppleUVDMEndpoint` | `com.apple.driver.AppleUVDMDriver` | `0xc0` |
| `IOPortTransportProtocolAppleUVDM` | `com.apple.driver.AppleUVDMDriver` | `0x130` |
| `AppleUVDMAceInterface` | `com.apple.driver.AppleUVDMDriver` | `0x20` |
| `AppleUVDMPDControllerInterface` | `com.apple.driver.AppleUVDMDriver` | `0x20` |
| `AppleHPMIECS` | `com.apple.driver.AppleHPM` | `0x108` |

Disk: Kext-Bundles ohne `MacOS/`-Binary; Code nur in Kernelcollection.  
Extract: `artifacts/kernel_extract/com.apple.driver.AppleUVDM` (LC_UUID `<UUID>`).

## Objekthierarchie (Registry + Klassen)

```
IOPortTransportComponentCC
  └─ IOPortTransportProtocolAppleUVDM     (AppleUVDMDriver)
        └─ AppleUVDMEndpoint (DataEP1…)   (extends EndpointInterface)
              ├─ IOUserClientClass → AppleUVDMUserClient
              └─ IOCFPlugInTypes → AppleUVDMLib.plugin
```

`AppleUVDMUserClient::start` verlangt Provider = `AppleUVDMEndpointInterface` (`safeMetaCast`, sonst Log „Provider not an AppleUVDMEndpoint“).

## UserClient-Modell

- Basis: `IOUserClient` + **IOUserClient2022** Dispatch (`externalMethod` → `dispatchExternalMethod`)
- **Kein** Override von `getTargetAndMethodForIndex` (nur Super-Import)
- Lifecycle: ctor → `initWithTask` → `start` → Methods → `clientClose`/`clientDied` → `stop`/`free`

## I/O-Forwarding

UserClient-Handler halten Provider-Pointer @ Objekt-Offset `+0xd8` (`AppleUVDMEndpointInterface*`).  
Calls gehen über Interface-VTable (z. B. `getTransportParameters` Slot `+0x8a0`, `lockBus` `+0x8a8`).  
`AppleUVDMEndpoint` speichert Downstream @ `+0xb0` und leitet weiter an Ace/PD-Interfaces.

Details: `UVDM_USERCLIENT_DISASM.md`, `UVDM_KERNEL_CALLGRAPH.md`.
