# H-BOOT-007 — RP2350 Research Platform V1

**Datum:** 2026-07-20  
**Board:** Waveshare RP2350-PiZero  
**Labels:** **BELEGT** · **WAHRSCHEINLICH** · **HYPOTHESE**

---

## 0. Kurzfazit

| Aussage | Label |
|---------|--------|
| RP2350-PiZero vom Mac erkannt (`/dev/cu.usbmodem1101`), BOOT→UF2, BootROM OK | **BELEGT** |
| Plattformziel = **Beobachten / Messen / Dokumentieren** (kein Exploit) | **BELEGT** (Auftrag) |
| HomePod USB-Zustände: `0x12B0` / `0x1281` / `0x12AC` bestätigt; `0x1227` nie | **BELEGT** |
| Hardreset → kein DFU; Finder-Restore → kein SecureROM-DFU | **BELEGT** |
| Getesteter USB-C-Splitter: Daten OK, aber Orange-Blinken / PD-Störung → **nicht** transparent | **BELEGT** |

---

## 1. Board-Bringup (heute)

| Check | Ergebnis |
|-------|----------|
| Mac erkennt RP2350 | ja |
| Seriell | `/dev/cu.usbmodem1101` |
| BOOT-Taste → UF2-Massenspeicher | ja |
| BootROM | OK |

→ Board **einsatzbereit** als Research-Instrument.

---

## 2. Plattform-Auftrag

**Primäres Forschungsinstrument** für HomePod-USB-Boot:

- Beobachten Enumeration / VID / PID  
- Zustandsmaschine (`0x1227` / `0x1281` / `0x12AC` / `0x12B0`)  
- Timing seit Power-On in ms  
- Logs reproduzierbar speichern  

**Explizit verboten in V1:**

- usbliter8 / Exploits  
- GPIO an HomePod-Pads  
- DFU erzwingen  
- Active USB-Payloads außer reiner Host-Enumeration/Descriptor-Read  

Code: `research_tool/`

---

## 3. Splitter-Testergebnis

| Aufbau | Beobachtung |
|--------|-------------|
| USB-Daten über Splitter/Adapter | HomePod erkannt, bootet |
| Mit Splitter | HomePod **orange blinkend** |
| Ohne Splitter, gleiches 30‑W-Netzteil | HomePod **normal** |

**Schlussfolgerung (BELEGT):** Der verwendete USB-C-Adapter verändert sehr wahrscheinlich die **USB-C/PD-Aushandlung** und ist **aktuell nicht** als transparente Strom+Daten-Lösung geeignet.

Für Timing-Forschung: erst Adapter/PD klären oder anderen Splitter/Inline-Pfad wählen; sonst Orange-Pfad = Power-UI (`0x12B0`), kein Recovery/DFU.

---

## 4. USB-State-Referenz (kanonisch)

| PID | State |
|-----|--------|
| `0x1227` | SecureROM DFU — **nie beobachtet** |
| `0x1281` | iBoot Recovery |
| `0x12AC` | RestoreOS |
| `0x12B0` | BootedOS |

Siehe auch `docs/H-BOOT-004_USB_STATE_REFERENCE.md`.

---

## 5. Phasen (V1)

| Phase | Inhalt | Status im Repo |
|-------|--------|----------------|
| 1 | USB Host init, Enum, VID/PID, Apple/HomePod-ID, Console, Zeitstempel | Scaffold + Module |
| 2 | Auto-Zustand + farbige Live-Wechsel | Module `pid_detector` / `state_machine` |
| 3 | USB Logger → `bootlog_NNN.txt` | Module `logger` |
| 4 | Boot-Timing Power→Attach→VID→PID→Config→Ready | Module `timing` |

Firmware-Build braucht Pico SDK + Pico-PIO-USB (Waveshare PIO-USB-Port). Siehe `research_tool/README.md`.

---

## 6. Architektur-Entscheidung

| Entscheidung | Begründung |
|--------------|------------|
| RP2350 statt Finder/MobileDevice/irecovery als Primärinstrument | reproduzierbare ms-Zeitbasis am Bus |
| PIO-USB Host (Board-Port) | Waveshare: dedizierter PIO-USB; Native-USB bleibt CDC zum Mac |
| Observation-only Policy | SecureROM-Übergabe bleibt blinder Fleck; Soft erzeugt kein `0x1227` |

---

## 7. Nächste Schritte

1. Pico SDK + PIO-USB einbinden, UF2 flashen, HomePod an **PIO-USB**-Port.  
2. Baseline-Log: Power-On → erster `0x12B0` in ms.  
3. Splitter erst wieder, wenn PD/Strom transparent (sonst Orange-Artefakt).  
4. Später (nicht V1): optionale Hardware-Trigger-Forschung — getrennt, mit Freigabe.
