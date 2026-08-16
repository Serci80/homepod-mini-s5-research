# LUNA-HW-002 – Praktische Ansteuerversuche (ohne S5-Zielpfad)

Capture: siehe `raw/LATEST_TS.txt`  
Host-Toolchain: `tests/probe_all.swift` → `bin/probe_all`  
Gerät: BootedOS `0x12B0`, paired, NCM `en12`/`en13`, kein DDI

## Scoreboard (Ziel: Hardware ohne S5)

| # | Komponente | Status | Praxis-Versuch | Warum |
|---|---|---|---|---|
| 1 | LED / LED-Treiber | 🔴 | USB-Claim aller IFs, HID-Scan (17 Geräte), CoreAudio, Bus-Scan | Kein LED/HID/Vendor-IF. Alle 5 USB-IFs exclusive (`usbmuxd` / `AppleUSBNCM*`). I²C/SPI der LED hängen hinter dem S5, nicht am Host-USB. Farbe/Helligkeit nicht setzbar. Orange-Blinken = Gerät-Firmware, nicht Host-Steuerung. |
| 2 | Lautsprecher / Amp | 🔴 | CoreAudio-Enumeration, ffmpeg AVFoundation, DNS-SD AirPlay/RAOP | Kein USB-Audio-IF, kein CoreAudio-Gerät „HomePod“. Amp Enable/Reset/Register vom Host unmöglich. AirPlay „<DEVICE_NAME>“ existiert **nur über WLAN/S5-Stack** → zählt nicht als S5-freier Amp-Pfad. |
| 3 | Mikrofone | 🔴 | CoreAudio + ffmpeg Input-Liste | Inputs: nur MacBook-Mic + Teams. Kein HomePod-USB-Mic, kein Capture-Endpoint. |
| 4 | Touch | 🔴 | HID-Scan nach HomePod/AudioAccessory/0x12B0 | 0 Treffer. Touchcontroller nicht als HID am Host. |
| 5 | Sensoren (Temp/Feuchte/Licht) | 🔴 | HID + USB-IF + IOKit unter HomePod | Keine Sensor-Devices/Reports am Host. |
| 6 | USB-C Stromversorgung | 🟡 | IOKit Power + HPM-Port | **Gemessen:** `UsbPowerSinkAllocation=500` mA, Host `kUSBBusCurrentAllocation=500`, Port-Limit 3000 mA, Port `UsbIOPort`→`Port-USB-C@2` (HPM). Keine mV-PDO-Werte in IORegistry exponiert; interne Rails (Amp/LED/Mic) nicht messbar ohne Teardown/S5. |
| 7 | Busse I²C/SPI/UART/I²S/PDM/GPIO | 🔴 | Scan unter HomePod-USB-Subtree | Sichtbar nur Classes `255` (Mux), `2`/`10` (NCM). Kein Host-seitiger I²C/SPI/UART/I²S/PDM-Scan des Zubehörs möglich. |

## Erreichbare Host-Schnittstellen (tatsächlich)

1. USB Multiplexor@0 — exclusive `usbmuxd`
2. NCM×2 — exclusive Kernel — `en12`/`en13` + CoreDevice-Tunnel
3. Kein weiteres Vendor-/Audio-/HID-Interface

## Testprogramme

- `tests/probe_all.swift` / `bin/probe_all` — USB-Claim-Check, HID, CoreAudio, I²C-Host
- `results/probe_all_run_*.txt`, `usb_claim_*.txt`, `audio_list_*.txt`, `hpm_power_*.txt`, `bus_scan_*.txt`, `dns_airplay_*.txt`, `dns_raop_*.txt`

## Harte Grenze (praktisch, nicht theoretisch)

Ohne Zerlegen und ohne Code auf dem S5 gibt es **keinen** Host-Pfad zu LED-Treiber, Amp-Registern, Mic-PDM, Touch oder Sensor-I²C. Der USB-Composite exponiert nur Transport (mux+NCM), keine Peripherie-Brücke.
