# RP2350 + usbliter8 — Checkliste

**Ziel:** Firmware und Werkzeugkette bereit, **ohne** HomePod-Anbindung bis DFU belegt.

---

## Einkauf

- [ ] Waveshare RP2350 USB-A (oder Zero / Pimoroni TINY2350 / Pico 2)
- [ ] USB-C-Kabel HomePod mini → Mac (bereits vorhanden für Restore-Tests)
- [ ] Abgeschnittenes Lightning→USB-A Kabelende **oder** passendes Host-Board mit USB-A
- [ ] Optional: Löten/R13-Entfernung laut [Waveshare-Host-Fix](https://qsantos.fr/2025/11/21/fixing-the-rp2350-usb-a-not-working-as-usb-host/)

## Host-Build (Mac)

- [ ] CMake installiert
- [ ] [Pico SDK 2.2.0](https://github.com/raspberrypi/pico-sdk) (Commit `a1438dff` laut upstream)
- [ ] [picotool](https://github.com/raspberrypi/picotool) + libusb
- [ ] ARM GNU Toolchain 15.2.Rel1
- [ ] `./clone_usbliter8.sh` ausgeführt
- [ ] Build: `cmake -S . -B build -DPICO_BOARD=waveshare_rp2350_usb_a -DPICO_SDK_PATH=... -DPICO_TOOLCHAIN_PATH=...`
- [ ] UF2 oder `picotool load` — LED idle (orange steady / breathing)

## Test ohne HomePod

- [ ] RP2350 enumeriert als COM-Port
- [ ] Idle-Log sichtbar
- [ ] Kein Gerät angeschlossen → kein Crash/Hang

## Vor HomePod (Rammbock)

- [ ] `docs/t8006_verification.md` gelesen — CPID `0x8006`, Kompatibilität **offen**
- [ ] DFU/Recovery-USB-PID gemessen (`docs/dfu_research_homepod.md`)
- [ ] `irecovery -q` erfolgreich
- [ ] `docs/file_relay_abgeschlossen.md` — Lockdown-Pfad nicht mehr für Crash-Daten

## Nach Exploit (falls Erfolg)

- [ ] USB-Serial enthält `PWND:[usbliter8]`
- [ ] `usbliter8ctl` (pyusb) installiert
- [ ] Kein weiterer Schritt ohne expliziten Auftrag (demote/boot raw iBoot)
