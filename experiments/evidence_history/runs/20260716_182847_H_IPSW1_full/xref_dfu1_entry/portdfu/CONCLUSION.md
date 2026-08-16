# PortDFU / UARP — Match-Logik vs HomePod-DFU

**Frage:** Ist PortDFU der fehlende Hebel für Consumer-`0x1227` am HomePod mini?

**Kurzantwort:** ❌ Nein. PortDFU ist ein **anderer USB-Mode** (`0xF014` / `0xF015`), Host-Pfad Ace3/UARP/`USBPortController*`. HomePod-IPSW hat **kein** UARP/Ace3-Asset. Soft+Restore-Watches sahen weder `0x1227` noch `0xF014`.

---

## ✔ Host-Match (MobileDevice x86_64)

### 1) PID-Prädikat („ist Restore-/iBoot-USB-Mode?“)

Adresse `0xe6ab0` (Slice x86_64):

| idProduct | Ergebnis |
|-----------|----------|
| `0x1226`…`0x1229` (u. a. classic DFU `0x1227`) | true |
| `0x1281` Recovery | true |
| `0x168A` | true |
| **`0xF014` PortDFU** | true |
| **`0xF015`** | true (sete) |
| sonst | false |

Artefakt: `portdfu/pid_is_irecv_mode.txt`  
Abgleich libirecovery: `IRECV_K_DFU_MODE=0x1227`, `IRECV_K_PORT_DFU_MODE=0xf014`.

### 2) Create-Dispatch bei USB-Connect

Nach `__AMRUSBDeviceCreateDevice`:

| Bedingung (Feld an Context) | Create |
|-----------------------------|--------|
| Flag @+4 == 0 | `__AMRecoveryModeDeviceCreate` |
| Flag ≠ 0 **und** mode-Feld @+8 **== 2** | **`__AMPortDFUModeDeviceCreate`** |
| Flag ≠ 0 **und** mode ≠ 2 | `__AMDFUModeDeviceCreate` (classic) |

Artefakt: `portdfu/create_call_sites.txt`

### 3) Restore-Stack PortDFU

- `_AMRestorePerformPortDFURestore`
- Strings: `USBPortController1,USBFirmware`, `Ace3Firmware`, `Ace3Binary`, `libAce3Updater.dylib`
- Hub-Fallback: „Looking for PortDFU device in the children of the hub“

= Firmware-Update für **USB-Port-Controller (Ace3)** auf dem **Host/Mac**, nicht SecureROM-DFU des HomePod-SoC.

---

## ✔ IPSW HomePod mini (dieser Run)

| Check | Ergebnis |
|-------|----------|
| `USBPortController*` / Ace3 / `*.uarp` in BuildManifest/Files | ❌ keine Treffer |
| `Firmware/dfu/iBSS|iBEC.b520` | ✔ classic Image4 DFU-Payloads |
| `ApInRomDFU` | nur Personalization-Condition |

→ Image erwartet classic ROM-DFU-Personalization, **nicht** PortDFU/UARP.

---

## Klassifikation für die Leitfrage

| Mode | USB-PID | HomePod beobachtet? | usbliter8 / checkm8-artig |
|------|---------|---------------------|---------------------------|
| BootedOS | `0x12B0` | ✔ | ❌ |
| Recovery | `0x1281` | ✔ | ❌ |
| RestoreOS | `0x12AC` | ✔ (Finder) | ❌ |
| Classic DFU | **`0x1227`** | ❌ nie | Ziel; Entry unbekannt |
| **PortDFU** | **`0xF014`/`0xF015`** | ❌ nie | ❌ anderer Silicon/Pfad |

**PortDFU erklärt nicht**, warum Soft/Restore kein `0x1227` liefern — und liefert auch kein Ersatz-PID für denselben Exploit-Contract.

---

## Nächster Gain (nach diesem Negativ)

Zurück zu **classic SecureROM-DFU-Entry** für AudioAccessory5,1 / CPID `0x8006`:

1. Welche Boot-/Power-/HW-Bedingung setzt SecureROM in DFU statt iBoot-Recovery?
2. Factory/MRE/SWD — dokumentiert ❓, hier nicht testbar.
3. Optional: Watch auch auf **`0xF014`** erweitern (niedrig; erwartet 0) — nur wenn Mac-Port-Controller verwechselt werden könnte.

Kein weiterer Finder-Restore-Watch ohne neue Hypothese.
