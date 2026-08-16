# xref_dfu1_entry — CONCLUSION

**Leitfrage:** Welche Hardware-/Boot-/Power-/USB-Bedingung unterscheidet Recovery/BootedOS von echtem Apple-DFU `0x1227` am HomePod mini?

**Stand:** 2026-07-16 (Analyse-only; keine Soft-/Restore-Wiederholung)

---

## ✔ Gesichert

| Aussage | Evidenz |
|---------|---------|
| IPSW hat DFU-Payloads `Firmware/dfu/iBSS.b520` + `iBEC.b520` | extract + `ibss_*` |
| `SupportedProductTypeIDs` DFU/Recovery = `0x22008006` = `(BDID<<24)\|CPID` | `product_type_ids.txt` — **nicht** USB-PID |
| `ApInRomDFU=True` ist nur **RestoreRequestRule**-Condition (Personalization wenn Gerät bereits in ROM-DFU) | `ApInRomDFU_contexts.txt`, iBSS rule[3] |
| Host kennt `AMDFUModeDevice*` / Proxies | `MD_nm_dfu.txt` — Client-API, kein Entry-Trigger |
| Soft + Finder-Restore → **0× `0x1227`** @ 50 ms | `docs/H_DFU4_CONSUMER_DFU.md` |
| PutIntoDFU historisch No-Op (PID blieb Recovery) | H-DFU-4 — nicht wiederholen |

## ⚠ Interpretation (nicht überclaimen)

- Image-seitiges „DFU“ ≠ Consumer-USB-Enumeration `VID 05AC / PID 1227`.
- `ApInRomDFU` setzt voraus, dass SecureROM bereits im DFU-State ist; die Rule erklärt **nicht**, wie Consumer-Geräte dorthin kommen.
- iBoot-Strings in raw im4p ohne Extract kaum nutzbar (`^[Dfup` Artefakt) — Payload-Extract ggf. nachziehen wenn Gain klar.

## ❌ Ausgeschlossen (Consumer-USB)

| Hebel | Ergebnis |
|-------|----------|
| EnterRecovery / SoftExit | nur `0x1281` / `0x12B0` |
| Finder Restore | `0x12B0`→`0x1281`→`0x12AC`→`0x12B0`, kein `0x1227` |
| PutIntoDFU Soft | No-Op |

## ✔ PortDFU/UARP ausgewertet — **nicht** HomePod-`0x1227`

Details: `portdfu/CONCLUSION.md` · SecureROM-Baum: `securerom/CONCLUSION.md`

| Fakt | Label |
|------|-------|
| PortDFU-USB-PID = **`0xF014` / `0xF015`** (Host-Match + libirecovery) | ✔ |
| Create wenn Connect-mode-Feld **== 2**; sonst classic `AMDFUModeDeviceCreate` | ✔ |
| Stack = Ace3 / `USBPortController*,USBFirmware` / UARP | ✔ |
| HomePod-IPSW: **kein** UARP/Ace3/USBPortController | ✔ |
| PortDFU als Hebel für Consumer-`0x1227` am mini | ❌ verworfen |
| SecureROM entscheidet `0x1227`; Consumer-Hebel greifen darunter | ✔ |
| Einziger belegter Host-Force = MRE + SWD-Fixture | ✔ (HW fehlt) |

## ❓ Offen (höchster Gain)

1. Physische SWD-/Strap-Bedingung am B520 (Teardown-Inventar).
2. Ob Retail-Units SecureROM-DFU jemals exponieren (Meta D).
3. Coldboot-Watch optional (niedrig).

## Nächster Analyse-Schritt

Teardown/Testpunkte + ggf. DeviceTree/iBoot aus full IPSW — **kein** Soft-/Restore-Repeat.
