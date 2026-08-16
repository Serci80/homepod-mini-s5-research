# USB Enumeration Flow – Phase 4.2

## Soll (wenn Lockdown möglich)

```
Plug → PD/CC link
  → TransportsProvisioned: CC + USB2 + USB3
  → TransportsActive: CC + USB2 (und/oder USB3)
  → XHCI port ConnectCount ≥ 1
  → IOUSBHostDevice (VID 0x05AC, PID 0x12B0)
  → IF0 Multiplexor → usbmuxd
  → MobileDevice notify → AMP / idevice / EnterRecovery
```

## Ist (Live 2026-08-02, Port-USB-C@2)

```
Plug → PD/CC link + AppleUVDM (0x7700)
  → TransportsProvisioned: CC, USB3, USB2
  → TransportsActive: CC only          ← BRUCH
  → USB2/USB3 nodes: Active=No, DataRate=0
  → XHCI: ConnectCount=0, kein HostDevice
  → usbmuxd idle (kein Gerät)
  → CoreDevice: HomePod "unavailable"
```

## Prozesskette (Reihenfolge)

```
1. AppleHPM / IOPort (Port-USB-C)     — CC aktiv
2. (fehlt) USB2/USB3 Transport Active
3. (fehlt) XHCI Connect
4. (fehlt) IOUSBHostDevice
5. usbmuxd                            — läuft, wartet
6. MobileDevice / AMPDevices*         — Discovery ohne USB-Gerät
7. lockdownd auf Gerät                — unerreichbar ohne Mux
```
