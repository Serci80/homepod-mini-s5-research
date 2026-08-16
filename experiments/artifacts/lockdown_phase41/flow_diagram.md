# Flow Diagram – Lockdown Path (Phase 4.1)

## Soll-Pfad (Recovery)

```mermaid
flowchart TD
  A[Power On] --> B[USB-C PD / CC]
  B --> C[AppleUVDM 0x7700<br/>Managementkanal]
  B --> D{USB Device Gadget<br/>enumeriert?}
  D -->|nein| E[Nur UVDM sichtbar<br/>LIVE 2026-08-02]
  E --> Z1[kein usbmux / kein Lockdown<br/>AMDeviceEnterRecovery unmöglich]
  D -->|ja| F[BootedOS USB 0x12B0]
  F --> G[IF0 Apple USB Multiplexor]
  F --> H[IF1-4 Dual NCM]
  G --> I[usbmuxd]
  I --> J[lockdownd auf Gerät]
  J --> K[AMDeviceConnect]
  K --> L[AMDeviceStartSession]
  L --> M[AMDeviceEnterRecovery<br/>Request EnterRecovery]
  M --> N[USB Re-Enum 0x1281 Recovery]
  N --> O[AMRestorable Restore]
  O --> P[0x12AC RestoreOS]
  P --> Q[0x12B0 BootedOS]
  N -.->|nie beobachtet Soft| R[0x1227 SecureROM DFU]
```

## Live vs. historisch

```mermaid
flowchart LR
  subgraph live [Live 2026-08-02]
    U[CC AppleUVDM HomePod 0x7700]
    U --> X[IOUSB leer]
  end
  subgraph hist [H-BOOT-014 2026-07-22]
    V[UVDM möglich parallel]
    W[IOUSB 0x12B0]
    W --> MUX[IF0 usbmuxd]
    MUX --> LD[Lockdown ideviceinfo OK]
  end
```

## Interface-Abhängigkeit MobileDevice

```
IOUSBHostDevice idProduct=0x12B0
  └─ Interface 0: 255/254/2 "Apple USB Multiplexor"
        └─ ExclusiveOwner: usbmuxd
              └─ USBMux → Lockdown port
                    └─ AMDevice* / EnterRecovery
```

Ohne diese Kette: **kein** offizieller Soft-Recovery-Pfad.
