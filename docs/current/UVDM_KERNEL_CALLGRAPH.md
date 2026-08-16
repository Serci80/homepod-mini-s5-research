# UVDM Kernel Callgraph & Klassendiagramm

Artefakte: `artifacts/kernel_callgraph.dot`, `artifacts/kernel_callgraph.svg`, `artifacts/kernel_xrefs.txt`, `artifacts/kernel_class_map.txt`

## Klassendiagramm (belegt)

```mermaid
classDiagram
  class IOPortTransportComponentCC
  class IOPortTransportProtocolAppleUVDM
  class AppleUVDMEndpointInterface
  class AppleUVDMEndpoint
  class AppleUVDMUserClient
  class AppleUVDMAceInterface
  class AppleUVDMPDControllerInterface
  class AppleUVDMLibPriv
  class AppleHPMIECS

  IOPortTransportComponentCC <|-- IOPortTransportProtocolAppleUVDM : provider BELEGT Info.plist
  AppleUVDMEndpointInterface <|-- AppleUVDMEndpoint : inheritance STARKE INFERENZ meta
  IOPortTransportProtocolAppleUVDM --> AppleUVDMEndpoint : creates DataEP* BELEGT registry
  AppleUVDMEndpoint --> AppleUVDMUserClient : IOUserClientClass BELEGT
  AppleUVDMUserClient --> AppleUVDMEndpointInterface : provider +0xd8 BELEGT start/cast
  AppleUVDMEndpoint --> AppleUVDMAceInterface : fwd +0xb0 STARKE INFERENZ
  AppleUVDMEndpoint --> AppleUVDMPDControllerInterface : lockBus path STARKE INFERENZ
  AppleUVDMLibPriv ..> AppleUVDMEndpoint : IOCFPlugIn BELEGT
  AppleHPMIECS ..> IOPortTransportComponentCC : parallel HPM STARKE INFERENZ
```

## Callgraph (Kanten mit Beleg)

```
Userspace Client
  --[IOCFPlugInTypes UUID 10903A4F BELEGT ioreg]-->
IOCreatePlugInInterfaceForService
  --[CFPlugInFactories BELEGT Info.plist]-->
AppleUVDMLibFactory
  --[sIOCFPlugInVTable Start BELEGT nm/disasm]-->
AppleUVDMLibPriv::startStatic @0x928
  --[IOServiceOpen import+disasm BELEGT]-->
IOServiceOpen(endpoint,type=0)
  --[IOUserClientClass BELEGT]-->
AppleUVDMUserClient::initWithTask @0xfffffe000a84a5e0
  --[bl clientHasPrivilege BELEGT]-->
IOUserClient::clientHasPrivilege("root")
  --[fail: 0xe00002c1 immediate BELEGT kernel]--> deny
  --[ok]-->
AppleUVDMUserClient::start @0xfffffe000a84a2e8
  --[setProperty IOUserClientEntitlements BELEGT]--> entitlement registered
  --[IOConnect* / externalMethod BELEGT]-->
externalMethod @0xfffffe000a84ab28 count=7
  --[dispatchArray BELEGT]-->
handlers _open…getTransportParameters
  --[vtable fwd to EndpointInterface BELEGT]-->
AppleUVDMEndpoint / Ace / PDController
  --[STARKE INFERENZ]-->
IOPortTransportProtocolAppleUVDM → CC/PD/HPM Hardware

AppleHPMIECS::{hpmIECSRead,Write} --[BELEGT own kext]--> local HPM HW
```

Jede Kante: siehe `artifacts/kernel_xrefs.txt`.
