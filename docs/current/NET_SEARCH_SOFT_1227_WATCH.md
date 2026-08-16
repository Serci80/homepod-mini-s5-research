# Netzrecherche: Soft-Pfad zu `0x1227` (Watch-S5 / t8006 Analogie)

**Datum:** 2026-07-18 · Frage: kommt SecureROM-DFU per Software zustande (gleicher Chip wie Apple Watch)?

## Kurzfazit

**Öffentlich gibt es keinen belegten Soft-only-Pfad** (nur USB/Host-API, ohne GPIO/Buttons/Debug-Port/SWD), der auf Watch S5 oder HomePod mini `PID 0x1227` erzeugt.

Gleicher SoC ≠ gleicher Einstieg. Watch-Community-DFU braucht **iBUS-Diagnoseport + Tasten-Timing**. Host-`EnterDFU`/`PutIntoDFU` ohne MRE/SWD ist **kein** True-Hardware-DFU.

---

## Quellen (öffentlich)

| Quelle | Aussage | Label für Soft-`0x1227` |
|--------|---------|-------------------------|
| [Apple Wiki — DFU Mode](https://theapplewiki.com/wiki/DFU_Mode) | Watch: iBUS + Crown/Side-Timing → DFU | **kein** Soft-only |
| dies. | „EnterDFU in MobileDevice **does not** enter true DFU Mode in the hardware“ | **BELEGT** (Wiki) |
| dies. | True DFU via `GPIO_FORCE_DFU` / DFU1+DFU2 Pins bei SecureROM-Start | Hardware-GPIO |
| dies. | Historisch: kaputte LLB im IPSW → Restore-Fehler → DFU-Loop (img3-Ära) | **alt**; für Image4/AudioAccessory **nicht** als aktueller Soft-Pfad belegt |
| [iDownloadBlog / iBUS Wiki](https://www.idownloadblog.com/2017/07/03/how-to-dfu-mode-apple-watch/) | Watch DFU nur mit Diagnose-Dongle + Buttons | Soft-only **nein** |
| [Apple Wiki — Astris](https://theapplewiki.com/wiki/Astris) | Factory-Debug über SWD-Kabel (Kong/Gorilla/…) | Soft-Host **+** Probe |
| Projekt live (PutIntoDFU) | RC=0, MRE=NULL, PID bleibt `0x1281`/`0x12B0` | Consumer-Soft **No-Op** |
| Apple Support / Finder Restore mini | Restore über USB, **kein** DFU-PID | Consumer-Pfad = Recovery/OS |

## Was „per Software“ oft verwechselt wird

1. **Recovery (`0x1281`)** — Soft möglich (`AMDeviceEnterRecovery`) ≠ SecureROM-DFU  
2. **RestoreOS (`0x12AC`)** — Finder-Restore — ≠ `0x1227`  
3. **AMDFUModeDevice\*** — nur wenn Gerät **schon** als DFU am Bus hängt  
4. **Watch-DFU-Guides** — Soft-Timing der **Tasten**, aber Einstieg braucht **iBUS-Hardware**  
5. **gaster / checkm8** — setzen voraus, dass `0x1227` **bereits** da ist (Gen1-HomePod-Port ≠ mini USB-C Soft)

## Ableitung für AudioAccessory5,1

| Hypothese | Label |
|-----------|--------|
| Soft-API allein → `0x1227` auf Production-mini (CPFM 03) | **widerlegt** (Projekt) + öffentlich **kein Gegenbeispiel** |
| Soft möglich nur mit AppleInternal MRE + SWD-Fixture | **WAHRSCHEINLICH** (MobileDevice-Strings + Astris-Doku) |
| Watch-Button-Rezept übertragbar auf mini | **HYPOTHESE falsch** — mini hat weder Crown noch iBUS-Port |

**Konsequenz:** Ohne Hardware-Trigger (FORCE_DFU/SWD/Debug-Port) bleibt `0x1227` auf dem mini aus Soft-Sicht unerreichbar — auch wenn der Chip wie die Watch ist.
