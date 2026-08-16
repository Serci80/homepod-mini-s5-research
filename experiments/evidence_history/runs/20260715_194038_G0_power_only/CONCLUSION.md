# G0 CONCLUSION – Power-only vs Mac-USB

**Run:** `20260715_194038_G0_power_only`  
**Operator:** „Netzteil steckt“ @ ~19:46 lokal  

---

## Bedingungen (BEWIESEN)

| Phase | USB HomePod | NCM | CoreDevice | Strom |
|---|---|---|---|---|
| Mac-USB Baseline / Reconnect | `0x12B0`, Sink 500 | en12/en13 | connected | Mac Source |
| Power-only | **kein** USB-Gerät | **keine** en12/en13 | nicht wired | Apple-Netzteil (Operator) |

Hinweis: Kurz `connecting` in CoreDevice während Power-only — **kein** NCM/USB-HomePod; Auswertung stützt sich auf SPUSB/ioreg/NCM-Abwesenheit.

LED: Operator hat Farbe/Blink **nicht** mitgeliefert → LED-Vergleich **FEHLT**.

---

## Consumer-Signal AirPlay (kritisch)

| Phase | `Wohnzimmer (2)` `_airplay` | model |
|---|---|---|
| Mac-USB | **nicht** resolvable / nicht in Browse | — |
| Power-only | **BEWIESEN: resolvable** `:7000` if11 | **`AudioAccessory5,1`** |

Zusätzlich Power-only: RAOP `E66BF76214D9@Wohnzimmer (2)` erscheint; HAP + Companion bleiben.

---

## Hypothesen-Urteil

| Hypothese | Urteil | Begründung |
|---|---|---|
| (1) Allein zu wenig/falscher PD-Vertrag (Pod kommt generell nie in Consumer-Modus ohne „richtigen“ PD) | **abgeschwächt / unwahrscheinlich als alleinige Ursache** | Unter Apple-Netzteil **ohne** Mac-USB erscheint HomePod-AirPlay wieder (**BEWIESEN**). |
| (2) Erkennung USB-Datenhost (`HostAttached`/Mux) | **WAHRSCHEINLICH** | Mac-USB: HostAttached true + kein AirPlay; Power-only: kein USB-Host + AirPlay da. |
| (3) Kombination Host + Mac-als-schwacher-Source | **SPEKULATION / noch offen** | Charge-Through (hohe PD **plus** Mac-Daten) nicht getestet — würde (2) vs (3) trennen. |

### Kernsatz

**BEWIESEN:** Das Fehlen von HomePod-AirPlay korreliert in diesem Lauf mit **Mac-USB-Attach** (Host+Mac-Strom), nicht mit „Netzteil-Versorgung generell unmöglich“.  

**WAHRSCHEINLICH:** Der Schalter ist (mit) der **USB-Host-/Service-Pfad**, nicht allein „fehlende PD-Spannung vom Netzteil“.  

**SPEKULATION:** Ob *nur* die 500‑mA-Mac-Source ohne Host denselben Effekt hätte — ungetestet.

---

## Artefakte

- `baseline/` · `steps/02_mac_usb/` · `steps/01_power_only/` · `diff/G0_diff.md`

## Nächster kleinster Test (optional)

**G5 Charge-Through** (lab-Adapter): PD vom Netzteil + Daten vom Mac → wenn AirPlay dann trotz Host **fehlt**, stützt (2); wenn AirPlay **da** ist trotz Host, stützt eher schwaches Mac-PD (Anteil von 3).
