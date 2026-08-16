# RP2350 + usbliter8 — Vorbereitung

**Projekt:** LunaPod_Export  
**Status:** Vorbereitung, noch kein Flash am HomePod

---

## Ziel

Hardware-Pfad für BootROM-Exploit [usbliter8](https://github.com/prdgmshift/usbliter8) über RP2350-Board — **orthogonal** zum NCM/Lockdown-Pfad.

## HomePod-Kontext (aus Projekt belegt)

| Feld | Wert |
|------|------|
| ProductType | `AudioAccessory5,1` |
| HardwarePlatform | `t8006` |
| CPID (`irecovery -a`) | `0x8006` |
| USB Normal-PID | `0x12B0` |
| usbliter8 Public-SoC-Liste | A12, A13, S4, S5 — **t8006 nicht genannt** |

**Kompatibilität usbliter8 ↔ t8006: nicht belegt.**

## Hardware (laut usbliter8-Upstream)

| Board | Hinweis |
|-------|---------|
| Waveshare RP2350 USB-A | Lightning→USB-A Kabel; ggf. R13 entfernen |
| Waveshare RP2350 Zero | |
| Pimoroni TINY2350 | |
| Raspberry Pi Pico 2 | |

**Nicht:** RP2040 für A13 laut Upstream instabil.

## Verkabelung (Upstream)

- GPIO12/13 = D+/D− (konfigurierbar)
- Kein USB-C-Kabel für Lightning-Umbau
- Kurzes Lightning-Kabelende

## Ablauf (Upstream, nicht am HomePod verifiziert)

1. Gerät in **DFU** (nicht „broken LLB“)
2. Von Mac trennen → an RP2350
3. Exploit ~0,7–1,2 s → Serial `PWND:[usbliter8]`

## Checkliste vor erstem HomePod-Versuch

- [ ] RP2350-Board + Kabel besorgt
- [ ] Pico SDK + usbliter8 gebaut (`picotool` Flash)
- [ ] DFU-USB-Deskriptor am HomePod **gemessen** (PID ≠ `0x12B0` erwartet)
- [ ] `irecovery -q` im DFU-Modus erfolgreich
- [ ] Erst dann RP2350 anschließen

## Repo-Befehle (noch nicht ausgeführt)

```bash
# Optional — externes Repo klonen (nicht Teil von LunaPod_Export)
git clone https://github.com/prdgmshift/usbliter8.git ../usbliter8
# Build laut upstream README (Pico SDK erforderlich)
```

## Sicherheit

- Physischer Zugriff, DFU-Modus, mögliche Daten-/Zustandsänderung
- Kein automatischer Reboot/Recovery aus LunaPod-Tools ohne expliziten Auftrag
