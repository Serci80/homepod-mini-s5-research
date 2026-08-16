# IECS-Analyse (AppleUVDM-Kontext)

## BELEGT Fakten

### UVDM Endpoint-Typ

Kernel-Stringtabelle (`AppleUVDMDriver`):

```
EP Unused
Discovery
Charger FW Update Protocol
Charger Telemetry Update
IECS Protocol          ← Live Protocol ID 4
Diagnostic Tester
Charger Authentication
Reserved
```

Live HomePod `DataEP1`: `Protocol Type=IECS Protocol`, `Protocol ID=4`, `EP Length=76`.

### HPM-IECS (paralleler Stack)

Klasse `AppleHPMIECS` (`com.apple.driver.AppleHPM`), Größe `0x108`.

| Methode | VA (Auszug) |
|---------|-------------|
| `hpmIECSWrite(...)` | `0xfffffe0009dfc630` |
| `hpmIECSRead(...)` | `0xfffffe0009dfc9d0` |
| `AppleHPMARMI2C::writeIECSReg` | `0xfffffe0009e00aac` |
| `AppleHPMARMI2C::readIECSReg` | `0xfffffe0009e00bc0` |

KC-Strings (älterer Dump): `kIECSRegisterData1`, `kIECSRegisterCommand`, `hpmIECSCommand`, max length 64 für IECS-Reg.

### Klassenbeziehung UVDM ↔ HPMIECS

| Aussage | Status |
|---------|--------|
| Beide nutzen den Namen „IECS“ | BELEGT Strings |
| `AppleUVDMEndpoint` **ist** `AppleHPMIECS` | **falsch** — getrennte Klassen/Kexts |
| HomePod-DataEP1 spricht HPMIECS-API direkt | **kein** Symbol-Xref belegt |
| IECS = Register-/Command-Kanal-Konzept | STARKE INFERENZ |
| IECS steuert SecureROM/DFU | **HYPOTHESE verworfen** / kein Beleg |

## Datenfluss (STARKE INFERENZ)

```
Userspace read/writeAccess|Stream
  → AppleUVDMUserClient
  → AppleUVDMEndpoint
  → Ace / PDController Interface
  → IOPortTransportProtocolAppleUVDM
  → IOPortTransportComponentCC (USB-C CC / PD)
```

Lokales HPM:

```
AppleHPM* → AppleHPMIECS::hpmIECSRead/Write → Controller-HW
```

## EP Length / VDOs

- Protocol HomePod: EP Length 44, Number of VDOs 3 — BELEGT Registry  
- DataEP1: EP Length 76, VDOs 0 — BELEGT  
- Semantik der beiden Längen: UNBEKANNT (unterschiedliche Schichten)

## Nicht annehmen

IECS/UVDM/`0x7700` steuern BootROM oder Soft-DFU — **kein** Kernel-Beleg.

## Phase IECS-4 Nachtrag (2026-08-02)

Siehe `artifacts/iecs4_phase/REPORT.md`.

| Aussage | Status |
|---------|--------|
| `getProtocolType`: IDs 0–6 benannt, ≥7 → Reserved/7 | **BELEGT** Disasm |
| `Endpoint::read/writeAccess` ohne Branch auf Protocol ID | **BELEGT** |
| Ace-Header Magic `0x43465561` (`aUFC`) + EP/Offset-Packing | **BELEGT** |
| Lightning Match Protocol ID **9** ≠ HomePod **4** | **BELEGT** |
| Adapter-DataEPs live ohne Protocol-Props | **BELEGT** ioreg |
| UVDM-Access ≡ `hpmIECSRead` | **nicht belegt** |

## Ace-Wire Nachtrag (2026-08-02)

Siehe `artifacts/ace_wire_phase/REPORT.md`.

| Aussage | Status |
|---------|--------|
| Access → `Ace::execute4cc` → `AppleHPM::atomic4CC` | **BELEGT** |
| FourCC Access=`aUFC`, Stream=`sUFC`, Mode=`mUFC` (+ `pUFC` in HPM) | **BELEGT** |
| Response: fail-Bit + `returnLen` aus `outExtData` | **BELEGT** |
| Transport max len `0x40` | **BELEGT** |
| VDO `EP Length` = Bytes +4/+5; HPM-Cmd `0x4b` Len `0x40` | **BELEGT** |

## VDO/Protocol-ID Nachtrag (2026-08-02)

Siehe `artifacts/vdo_4cc_phase/REPORT.md`.

| Aussage | Status |
|---------|--------|
| `Endpoint::setProperties` setzt Protocol Type/ID aus Protocol-VDO-Read | **BELEGT** |
| AppleVDO-Typen 1–8 = Identity-Property-Namen (Serial…Hardware Version) | **BELEGT** Jumptable-Strings |
| SOPType: SOP / SOPPrime / SOPPrimePrime / Error | **BELEGT** Strings |
| Boot-Args `uvdmlog` / `uvdmdebug` | **BELEGT** Strings |
