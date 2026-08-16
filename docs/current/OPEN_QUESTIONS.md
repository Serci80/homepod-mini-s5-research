# Offene Punkte

1. **Exit Recovery ohne Restore/Update** — Software-API vorhanden (`SetAutoBoot`+`Reboot`), aber kein Zustandswechsel zu BootedOS belegt.
2. **Sleep / Wake** — Capability `postdarwinnotification` vorhanden; kein sicherer Notification-Name, kein erfolgreicher Post.
3. **Weitere CoreDevice-Dienste** — DDI für AudioAccessory fehlt; viele RSD/Mux-Dienste EOF nach SecureStart.
4. **Orange LED vs. BootedOS** — LED kann blinken trotz PID `0x12B0`.
5. **Post-Restore-Abort** — Live 2026-07-18: PID `0x1281` Recovery (`docs/H-BOOT-003_POST_RESTORE_ABORT.md`); kein unbekannter Zwischenzustand belegt.
6. **USB-Referenz** — `docs/H-BOOT-004_USB_STATE_REFERENCE.md` ist kanonisch; offene Punkte dort §5 (kurzer Pre-12B0-Zustand, `0x1227`, Testpads, HW-DFU-Trigger, CC/VBUS-Timing).
5. **AMDeviceWakeupOperation** — nur Symbol/Strings, nie ausgeführt / nie als Exit belegt.


## 2026-07-16 usbliter8 / DFU
- [ ] Wie erreicht AudioAccessory5,1 DFU `0x1227`? → **SecureROM-Zweig**; Consumer-USB negativ; Force-Pfad = MRE+SWD (`securerom/CONCLUSION.md`)
- [ ] SWD/Testpunkt-Lage am mini (Teardown-Inventar, nicht destruktiv) → Stand: `docs/H-BOOT-002_GOLDEN_TESTPADS.md` — öffentliches Pinout fehlt; Gen1≠mini; DMM-Ereignis ≠ SecureROM
- [ ] RP2040 vs RP2350 t8006 Delay-Kalibrierung auf realem DFU-Target
- [ ] USB-Host-API-Abstraktion ohne Regression des PIO-Backends
