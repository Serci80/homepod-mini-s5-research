# SecureROM-Entry b520 / S5 (t8006) — Synthese

**Leitfrage:** Welche Hardware-/Reset-/Boot-Bedingung bringt AudioAccessory5,1 von BootedOS/Recovery zu USB-Enumeration **`VID 05AC / PID 0x1227`** (classic SecureROM-DFU)?

**Stand:** 2026-07-16 — Analyse-only; Soft/Restore/PortDFU/Hulk/PutIntoDFU nicht wiederholen.

---

## Plattform (✔)

| Feld | Wert |
|------|------|
| Product | AudioAccessory5,1 |
| Board | `b520ap` / BDID `0x22` |
| SoC | S5 / Platform `t8006` / CPID `0x8006` |
| IPSW Match-ID DFU+Recovery | `0x22008006` = `(BDID<<24)\|CPID` — **nicht** USB-PID |
| Build | 26.5 / 23L471 |

---

## Entscheidungsbaum: wer setzt welchen USB-Mode?

```
Reset / Power-on
        │
        ▼
   SecureROM (ROM)
        │
        ├─[DFU-Entry-Bedingung erfüllt]──► USB 0x1227  "Apple Mobile Device (DFU Mode)"
        │                                       │
        │                                       └─ Host lädt iBSS.b520 (ApInRomDFU-Personalization)
        │
        └─[normaler Boot]──────────────► LLB / iBoot
                                              │
                                              ├─ Recovery-Befehl / Restore ──► USB 0x1281
                                              └─ Darwin ────────────────────► USB 0x12B0
                                                     │
                                                     └─ Finder Restore mid ──► USB 0x12AC
```

| Stufe | Wer entscheidet | Beobachtet am mini? |
|-------|-----------------|---------------------|
| SecureROM → `0x1227` | **ROM-Policy / Straps / externes Force** | ❌ nie |
| iBoot → `0x1281` | Soft EnterRecovery / Restore-Start | ✔ |
| Darwin → `0x12B0` | normaler Boot | ✔ |
| RestoreOS → `0x12AC` | Finder Restore | ✔ |

**Konsequenz:** Alle Consumer-USB-Hebel, die wir getestet haben, greifen **unterhalb** SecureROM (iBoot/Darwin). Sie können Recovery/RestoreOS erzeugen, aber **nicht** den ROM-DFU-Zweig.

---

## ✔ Ausgeschlossen (Consumer-USB / Soft)

| Hebel | Ergebnis |
|-------|----------|
| EnterRecovery / SoftExit | nur `0x1281`/`0x12B0` |
| Finder Restore | `12B0→1281→12AC→12B0`, 0× `0x1227` |
| `AMRestorableDevicePutIntoDFU` ohne MRE | RC=0, No-Op, PID unverändert |
| Touch/Power/USB-C Hulk | durchgängig BootedOS |
| PortDFU (`0xF014`) | anderer Silicon (Ace3); nicht HomePod-IPSW |

---

## ✔ Image sagt: DFU-Konzept existiert — Entry nicht

| Artefakt | Bedeutung |
|----------|-----------|
| `Firmware/dfu/iBSS\|iBEC.b520` | Payload **nach** ROM-DFU |
| `ApInRomDFU=True` in RestoreRequestRules | Personalization **wenn bereits** in ROM-DFU (+ Demote) |
| iBSS-Payload-Strings | enthält **beide** USB-Namen: `(DFU Mode)` und `(Recovery Mode)`; Serial-Template mit `IBFL`; `arm-io/usb-complex/usb-device` |
| iBSS ≠ SecureROM | iBSS kann DFU-Protokoll fortsetzen; **setzt den ROM-Entry nicht** |

Artefakte: `iBSS.b520.payload.bin`, `ibss_payload_strings.txt`

---

## ✔ Manufacturing-/Service-Pfad (Host-seitig belegt, HW fehlt)

Einzige bekannte **Host-API**, die DFU **aktiv** erzwingen soll:

```
AMRestorableDevicePutIntoDFU
  → braucht libMobileRestoreInternalExtensions (_MREPutIntoDFU ≠ NULL)
  → CopySerialDeviceSWDName  (GorillaSWD / KongSWD / HIDBridgeSWD / …)
  → MREPutIntoDFU(swdName)   → physische SWD/Astris-Fixture-Aktion
```

| Komponente | Consumer-Mac | Rolle |
|------------|--------------|-------|
| MRE-Dylib | ❌ fehlt | Backend |
| SWD-Fixture | ❌ fehlt | Reset/Force in SecureROM-DFU |
| `AMDFUModeDevice*` | vorhanden | **passiv** — nur wenn USB schon `0x1227` |

Quellen: LunaPod `MRE_DFU_INFRASTRUCTURE_ANALYSIS.md`, Runtime `confirmed_noop_without_MRE`.

**Hypothese (⚠):** Factory/Service setzt SecureROM-DFU über **SWD/Astris-Reset-Sequenz**, danach enumeriert das Gerät als `0x1227`. Das ist der dokumentierte Apple-interne Pfad — hier nicht reproduzierbar ohne Fixture.

---

## ⚠ Nicht verwechseln (Kernel „DFU“ ≠ SoC-ROM)

| String / Subsystem | Was es ist |
|--------------------|------------|
| `AppleFillmoreUserClient: issuing enter DFU` | **nRF/Fillmore** (BT-Companion) Firmware-DFU — nicht S5-SecureROM |
| `AppleAstrisGpioProbe` + `allow_swd_updates` | Live-OS Debug-GPIO; braucht Boot-Arg; **nicht** USB-`0x1227`-Entry |
| AppleHPM / USB-C „forced DFU“ | Port-Controller-Workarounds |
| PortDFU `0xF014` | Ace3 Mac-Port — verworfen |

---

## ❓ Was die SecureROM-Entry-Bedingung sein könnte

Ohne ROM-Dump / Fixture bleiben nur Klassen:

| Klasse | Inhalt | Status |
|--------|--------|--------|
| **A — Externes Force (MRE/SWD)** | Fixture hält Debug-Interface, MREPutIntoDFU | ✔ Host-Pfad; ❓ physische Pins am mini |
| **B — Boot-Straps / GPIO beim Reset** | undokumentierte Strap-Kombination (kein Consumer-Button-Mantra) | ❓; Hulk negativ für Touch/Power |
| **C — Power/USB-Race beim Cold-Reset** | Timing VBUS vs. Daten vs. Reset | ❓ niedriger Gain; optional Watch |
| **D — Consumer-DFU absichtlich tot** | Retail-Units exponieren ROM-DFU nie | ⚠ Meta; Soft+Restore stützen, A widerlegt „unmöglich“ nicht |

**Nicht erwartet:** iPhone-Style Volume/Side-Button-DFU (HomePod nicht in TheAppleWiki-Liste; kein äquivalentes UI).

---

## Nächster Gain (Priorität)

1. **Dokumentieren / suchen:** öffentliche/Teardown-Hinweise auf SWD-/Testpunkt-Pads am HomePod mini (B520) — ohne destruktives Arbeiten nur Inventar.
2. **iBoot/DeviceTree extrahieren** (full IPSW `all_flash/`), falls verfügbar — Boot-Args / `usb-device` / recovery-properties für Straps.
3. Optional niedrig: Cold-unplug Watch inkl. PID `0x1227` **und** `0xF014` (erwartet 0).
4. ❌ Kein Soft-/Restore-/PutIntoDFU-Repeat.

## Live-Validierung 2026-07-16 (`20260716_204059_securerom_live`)

| Test | Ergebnis | Label |
|------|----------|-------|
| Baseline USB | nur `0x12B0` HomePod | ✔ |
| MRE-Dylib | absent | ✔ |
| Soft-Reboot + 120 s @ 50 ms | 880× `0x12B0`, 294× `none`, **0× `0x1227`/`0xF014`** | ✔ Synthese bestätigt |
| Post-Dwell 30 s | nur `0x12B0` | ✔ |

**Interpretation:** Darwin-Restart durchläuft SecureROM, enumeriert aber **kein** Consumer-DFU — DFU-Zweig braucht zusätzliche Entry-Bedingung (Fixture/Straps), nicht nur Reset.

### Coldboot-Watch `20260716_204400_securerom_coldboot_watch`
| Ergebnis | Wert |
|----------|------|
| seen_1227 / seen_f014 | 0 / 0 |
| Samples | 1216× `0x12B0`, **0× `none`** |
| Operator-Unplug | ❌ nicht ausgeführt (kein Bus-Drop) |

### FINAL `20260716_205026_securerom_coldboot_FINAL`
| Ergebnis | Wert |
|----------|------|
| Poll | 50 ms |
| Operator | `TIMEOUT_NO_UNPLUG` (2400× `0x12B0`) |
| seen_1227 / f014 | 0 / 0 |

**Consumer-Coldboot-Pfad: ABGESCHLOSSEN** — keine Wiederholung (Operator-Anweisung 2026-07-16).

