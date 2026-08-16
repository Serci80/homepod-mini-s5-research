# DFU / Recovery — HomePod mini (Recherche)

**Datum:** 2026-07-10  
**Gerät:** `AudioAccessory5,1` (HomePod mini)

---

## Belegter Ist-Zustand (Repo)

| Aspekt | Befund |
|--------|--------|
| Normal-USB | PID `0x12B0`, Mux+NCM, kein DFU-IF |
| `irecovery -m` / `-q` | „Unable to connect“ (Gerät nicht im Recovery/DFU) |
| `AMDeviceEnterRecovery` | **nicht** ausgeführt (Zustandsänderung) |

---

## Apple-dokumentiert: Restore (nicht klassisches DFU-Mantra)

Quelle: [Apple Support — Reset/Restore HomePod mini](https://support.apple.com/en-us/108389)

| Schritt | Inhalt |
|---------|--------|
| Voraussetzung | HomePod mini per **USB-C** am Mac |
| UI | Finder → Gerät erscheint → **Restore HomePod** |
| LED | Orange blinkend = Restore/Update-Zustand (laut Drittquellen) |

**Abgrenzung:** Das ist **Firmware-Restore über Host**, nicht die TheAppleWiki-„DFU-Tastensequenz“ (Volume Down + Side Button o. ä.).

---

## TheAppleWiki DFU (A11+ ohne Home-Button)

Quelle: usbliter8 README verweist auf [TheAppleWiki DFU A11+](https://theapplewiki.com/wiki/DFU_Mode#A11_and_newer_devices_without_clickable_home_buttons_(iPhone_8_and_above,_iPad_Pro_2018_and_above,_iPad_Mini_2021,_iPad_Air_2020_and_above,_iPad_10th_generation))

| Punkt | HomePod mini |
|-------|--------------|
| Home-Button-DFU | **nicht anwendbar** (kein Home-Button) |
| HomePod in TheAppleWiki-Liste | **nicht** in verlinktem Abschnitt |
| usbliter8: „nicht broken LLB“ | Für HomePod **unbekannt** |

---

## Offene Punkte (vor RP2350/Rammbock)

1. **USB-PID im Restore-Modus** messen (erwartet ≠ `0x12B0`) — nur bei bewusstem Restore-Versuch
2. Ob Restore-Modus = BootROM-DFU für usbliter8 — **nicht belegt**
3. Hardware-Sequenz für echten DFU ohne Finder-Restore — **nicht dokumentiert** für HomePod mini
4. `irecovery -q` erst nachweisen, bevor RP2350 angeschlossen wird

---

## Empfohlene Reihenfolge (read-only bis PID belegt)

```
Normalmodus-Baseline (erledigt)
    → bewusster Restore-Versuch ODER dokumentierte Recovery-Sequenz (manuell)
    → ioreg / system_profiler USB loggen
    → irecovery -q
    → erst dann RP2350 + usbliter8
```

**Kein Rammbock** (RP2350-Exploit am Gerät) vor erfolgreichem DFU/Recovery-USB-Nachweis.
