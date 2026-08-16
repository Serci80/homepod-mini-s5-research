# H-DFU-4 — Existiert Consumer-USB-DFU (`0x1227`) am HomePod mini?

**Hypothese:** AudioAccessory5,1 exponiert unter Consumer-Bedingungen **kein** sichtbares USB-DFU (`VID 0x05AC` / `PID 0x1227`).

**Methode:** nur Beobachtung + bereits freigegebene Soft-State-Wechsel. **Kein** PutIntoDFU-Replay.

---

## Evidenzlage

| Quelle | Beobachtung | Label |
|--------|-------------|-------|
| Alle Evidence-CSVs / Polls (Scan 2026-07-16) | **kein** Treffer `0x1227` / `4647` in Captures | ✔ |
| BootedOS-Baseline `20260716_174813_dfu_pid_watch` | nur `0x12B0` / kurz `none` | ✔ |
| PutIntoDFU Runtime 2026-07-11 | RC=0, MRE=NULL, PID blieb `0x1281`, kein DFU | ✔ No-Op (nicht wiederholen) |
| DFU-Hulk-Sweep (historisch) | kein DFU-PID | ✔ |
| **H-DFU-4 Soft** `20260716_175407_hdfu4_recovery_dfu_watch` | EnterRecovery+SoftExit, Poll 50 ms / 120 s: **522× `0x1281`, 5617× `0x12B0`, 1184× none, 0× `0x1227`** | ✔ Soft-Pfad negativ |
| **H-DFU-1 / Plan C** `20260716_175927_G3_restore_dfu` + watch `180016` | Finder Restore: `0x12B0`→`0x1281`→`0x12AC`(~5.4 min)→`0x12B0`; **0× `0x1227`** @ 50 ms | ✔ Restore-Fenster negativ |
| IPSW enthält `Firmware/dfu/` + Rule `ApInRomDFU` | Image-seitig DFU-Konzept existiert | ✔ ≠ USB-PID beobachtet |
| MRE/Astris/SWD Strings | Factory-Pfad plausibel | ⚠ nicht testbar hier |

---

## Zwischen-Verdict

| Aussage | Label |
|---------|-------|
| Soft-Pfade (BootedOS, EnterRecovery, SoftExit, PutIntoDFU-No-Op, Hulk) erzeugen **kein** Consumer-`0x1227` | ✔ bestätigt |
| Offizieller Finder-**Restore** (Recovery→RestoreOS→BootedOS) erzeugt **kein** Consumer-`0x1227` @ 50 ms | ✔ bestätigt (H-DFU-1) |
| „DFU ist auf diesem SoC unmöglich“ | ❓ **nicht** bewiesen — Factory/MRE offen |
| usbliter8 kann **jetzt** gegen dieses Gerät nicht validiert werden | ✔ Blocker bleibt |
| Nächster Beobachtungs-Hebel mit Gain | Plan B Kaltboot (niedrig); sonst Meta Plan D / ARCH-1 |

---

## Verworfene Folgeaktionen

- ❌ PutIntoDFU erneut  
- ❌ RP2350 anstecken „zum Erzwingen“ ohne DFU  
- ❌ usbliter8 gegen `0x12B0`/`0x1281` starten  

## Nächste Pläne (H-DFU-4)

| Plan | Aktion | Wann |
|------|--------|------|
| **B** | Cold unplug/replug + 50 ms Watch | optional, niedriger Gain |
| **C** | Offizieller Restore + DFU-Watch parallel | ✔ DONE 2026-07-16 — negativ |
| **D** | Meta: Consumer-DFU = nicht vorgesehen → Fokus ARCH-1 + Factory-Doku | **nächster sinnvoller Schritt** |

**Stand nach Plan C:** Consumer-USB-DFU unter Soft + offiziellem Restore **nicht** beobachtet. usbliter8 am HomePod weiter blockiert.
