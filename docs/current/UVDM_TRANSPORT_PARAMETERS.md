# AppleUVDMTransportParameters & Transportstrukturen

## `AppleUVDMTransportParameters` — BELEGT Größe 4

| Beleg | Ort |
|-------|-----|
| Dispatch `checkStructureOutputSize = 4` | `dispatchArray[6]` |
| Lib initial `*outSize = 4` | `getTransportParameters` @ `0x1134` |
| Ace schreibt genau 4 Bytes | `AppleUVDMAceInterface::getTransportParameters` @ `0xfffffe000a84eff4` |

### Feldlayout (Ace-Fill)

```
offset 0: uint16_t  = 0x0040   // BELEGT store
offset 2: uint8_t   = 0x10     // BELEGT store
offset 3: uint8_t   = 0x14     // BELEGT store
```

| Feld | Bedeutung | Status |
|------|-----------|--------|
| +0 `0x40` | Max Message/Payload-Länge 64 | **BELEGT** Nutzung (Stream-Check `> 0x40` + Ace/HPM 4CC-Pfad; siehe `ace_wire_phase/REPORT.md`) |
| +2 `0x10` | — | UNBEKANNT |
| +3 `0x14` | — | UNBEKANNT |

Keine weiteren Felder belegt. Keine Pointer in der Struct.

## Endpoint / DataEP1 (Registry — BELEGT live)

| Property | HomePod DataEP1 |
|----------|-----------------|
| Class | `AppleUVDMEndpoint` |
| Protocol Type | IECS Protocol |
| Protocol ID | 4 |
| EP Length | 76 |
| Number of VDOs | 0 (am EP); 3 am Protocol |

C++-Objektgröße Endpoint: `0xc0` (`ipsw kernel cpp`). Interne Feld-Offsets außer Provider `+0xb0` / UC `+0xd8`: **UNBEKANNT** ohne DWARF.

## readAccess / writeAccess / Streams

Signaturen aus **nm** (Endpoint + UserClient) — BELEGT Typen, keine erfundenen Namen:

```
AppleUVDMEndpoint::readAccess(unsigned char*, unsigned char, unsigned char*, unsigned short, unsigned char*)
AppleUVDMEndpoint::writeAccess(unsigned char*, unsigned char, unsigned short, unsigned char*)
AppleUVDMEndpoint::readStream(unsigned char*, unsigned short, unsigned short*, unsigned char*, unsigned char*, unsigned char)
AppleUVDMEndpoint::writeStream(unsigned char*, unsigned short, unsigned char, unsigned char*)
```

Paketlayout im Kernel (MemoryDescriptor vs Inline): **UNBEKANNT** im Detail; Userspace-Lib nutzt `vm_allocate` + Scalar-Adressen (RE-001).

## VDO

Driver-Strings: `Number of VDOs`, `getAppleVDOs`, `AppleVDO of type %s and of length %u`.  
Ace `getAppleVDOs` allokiert `0x40` Bytes — BELEGT. Vollständiges VDO-Struct-Layout: **UNBEKANNT**.

CSV: `artifacts/kernel_struct_layouts.csv`
