# HRT-RESEARCH-029 — HomePod mini Statusprüfung (Delta seit letztem Stand)

**Messzeit:** 2026-07-24 ~20:25 CEST  
**Vergleichsbasis:** H-BOOT-014 (2026-07-22) + Knowledge-Index / InputVector-Modell  
**Evidence:** `evidence/runs/20260724_202455_hrt029_status/`  
**Policy:** Observation only · nur Delta · keine Wiederholung bekannter Fakten

---

## Live-Messung (dieser Host)

| Kanal | Ergebnis 2026-07-24 |
|-------|---------------------|
| ioreg Apple-USB | **0** Geräte (`usb_apple_summary.json` = `[]`) |
| system_profiler SPUSBDataType | **0 Bytes** (wie zuvor leer möglich) |
| idevice_id / ideviceinfo | **No device found** |
| irecovery | **Unable to connect** |
| xcrun devicectl | **CoreDeviceService timeout** / keine Device-Liste |
| idevicerestore | **nicht installiert** |
| Apple Configurator | **nicht installiert** |

**Konsequenz:** Kein Delta zur Erkennung messbar — HomePod war **nicht** am Bus. Statusprüfung der Host-Erkennung ist **nicht möglich**, bis das Gerät wieder steckt.

---

## Externe Suche (Delta-Filter)

### GitHub (API 2026-07-24)
- **usbliter8:** ~36 Repos; mehrere Updates **heute** (Forks/READMEs/Firmware-Spiegel, z. B. `pwnerblu/surrealra1n`). Betrifft Exploit-Ökosystem **nach** DFU — **kein** neuer mini-Entry.
- **HomePod-Repos:** Updates zu AirPlay/HomeKit/Sensor-Loggern — **kein** DFU/`0x1227`/`b520ap`-Entry.
- **libirecovery:** letzte Commits 2026-04 (iPad Air M4 / iPhone 17e) — **kein** HomePod-DFU-Delta.
- **Kein** Repo mit dokumentiertem Consumer-`0x1227`-Entry für AudioAccessory5,1.

### Reddit
- Keine Treffer zu erfolgreichem **HomePod-mini-SecureROM-DFU-Entry** / neuem `0x1227`-Pfad seit unserem Stand.

### Öffentliche Medien (usbliter8)
- Weitere Berichte (HomePod mini / S5 in Affected-Listen).  
- **Kein neuer DFU-Einstieg:** Exploit setzt weiterhin **bereits DFU (`0x1227`)** + physischen USB-Host voraus.  
- Für unser Modell: betrifft **Post-Entry** (nach BootPath=DFU), nicht `InputVector`.  
- Im Projekt bereits bekannt (`vendor/usbliter8_arch1/`, Live **BLOCKED** ohne `0x1227`) → **kein Forschungs-Delta**.

### Apple
- Support „Restore HomePod mini via USB-C/Finder“: Consumer-Restore-Pfad — **kein** SecureROM-DFU, **kein** neuer Device-State.  
- Kein Hinweis auf neue MobileDevice-/Configurator-Device-States für mini-DFU in dieser Prüfung.

### Gen1-HomePod (Debug-Port / checkm8-Ökosystem)
- Öffentliche Restore-/Adapter-Docs betreffen **Gen1** (`AudioAccessory1,1` / ältere CPID), nicht mini-Consumer-USB-C-DFU-Entry.  
- **Kein** neuer belegter `0x1227`-Weg für **AudioAccessory5,1**.

---

## Antworten (nur Delta)

| # | Frage | Antwort |
|---|--------|---------|
| 1 | Neue Erkenntnisse? | **Nein** für InputVector / BootPath / USB-IDs. Live-Gerät fehlte. Öffentlich nur bekannte usbliter8-Post-DFU-Narrative. |
| 2 | Heute anders erkannt? | **Nicht prüfbar** (nicht verbunden). |
| 3 | Neuer DFU-Weg? | **Nein** gefunden. |
| 4 | USB-IDs / Device-States geändert? | **Nein** beobachtet; kein neues PID. |
| 5 | Neue Open-Source-Erkenntnisse (Entry)? | **Nein** für mini SecureROM-Entry. |
| 6 | Relevant geändert seit letztem Stand? | **Nein** am Forschungsmodell. Einzig: Host-Umgebung ohne Gerät + Tooling (idevicerestore/Configurator absent) — kein Geräte-Delta. |

---

## Einordnung ins Modell

```
InputVector(?) → SecureROM → BootPath
```

Diese Prüfung liefert **keinen** Ausschluss und **keinen** positiven Input — mangels Gerät und mangels neuer öffentlicher Entry-Fakten.

**Nächster sinnvoller Status-Schritt:** HomePod anstecken → 5-Minuten-Delta gegen H-BOOT-014 (PID, Interfaces, CoreDevice, irecovery).

---

*Ende HRT-RESEARCH-029*
