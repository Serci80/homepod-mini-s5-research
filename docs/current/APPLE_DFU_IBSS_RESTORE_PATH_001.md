# Offizieller Apple-Restore-Pfad: SecureROM-DFU → iBSS → … → BootedOS

**Gerät:** HomePod mini · AudioAccessory5,1 · b520ap · t8006 / CPID `0x8006` · BDID `0x22`  
**Quellen:** USB-DFU Spec · libirecovery / idevicerestore · IPSW BuildManifest 26.5/23L471 · Projekt H-BOOT-004/006 · Soft-DFU Primärartefakt 2026-08-06  

Labels: **FAKT** | **STARKE INFERENZ** | **HYPOTHESE** | **UNBEKANNT**

**Grenze:** Live-Capture DFU→iBSS am mini **fehlt**. Soft-DFU bis `MODE: DFU` ist **FAKT**. Wire-Details aus OSS = **STARKE INFERENZ** für Apple-Host-Äquivalenz.

---

## Teil A — Erster DFU-USB-Kontakt bis Sprung in iBSS

### A0. Ausgang

SecureROM enumeriert **`05AC:1227`**, `irecovery` MODE DFU, Serial mit CPID/ECID/NONC/SRTG. **FAKT** (Referenzpod).

### A1. DFU-Class-Requests (Host)

`bmRequestType = 0x21` (Host→Device, Class, Interface):

| bRequest | Name | Rolle |
|----------|------|-------|
| 1 | DFU_DNLOAD | Chunks; DFU-Paketgröße typ. **0x800**; `wValue` = Index |
| 1, wLength 0 | DNLOAD Finish/ZLP | Abschluss (`NOTIFY_FINISH`) |
| 3 | DFU_GETSTATUS | Status (Antwort typ. `0xA1`) |
| 4 | DFU_CLRSTATUS | Fehler |
| 6 | DFU_ABORT | Abbruch |

**FAKT** libirecovery `irecv_send_buffer`.

Zusätzlich vorher: Standard-GET_DESCRIPTOR / Serial-String. **FAKT**.

### A2. TSS / Ticket — vor dem Wire-Image

1. Nonce aus Device-Info/Serial  
2. TSS mit BuildIdentity (Chip/Board/Digest, `ApInRomDFU`-Rules → EPRO/ESEC)  
3. `ApImg4Ticket` stitchen in iBSS-IM4P → IMG4  

**FAKT** idevicerestore `personalize_component` + Manifest `Personalize: True`.

### A3. Image4 auf dem Wire

- **Beginn:** erster DFU_DNLOAD des **personalisierten** iBSS-IMG4  
- **Einzige Komponente an die BootROM:** iBSS (`IM4P` type `ibss` + Ticket)  
- Roh-`im4p` aus IPSW ohne Ticket: Production-Ablehnung erwartet  

### A4. BootROM Accept/Reject

Nach vollständigem Transfer + Finish: Image4-Verify (Typ, Digest, Signatur, ECID/Nonce, Tags, 0x8006/0x22).  
OK → Jump iBSS; Fail → bleibt DFU / Error.  
**STARKE INFERENZ**; ROM-Opcodes **UNBEKANNT**.

### A5. Reenum in Teil A

Während Upload: bleibt `0x1227`. Nach Accept: Disconnect → Reconnect (oft noch DFU unter iBSS). **FAKT** OSS; Live-PID **UNBEKANNT**.

---

## Teil B — Nach iBSS bis BootedOS (Fortsetzung)

### B1. iBSS läuft (kurz)

| Aspekt | Inhalt | Label |
|--------|--------|-------|
| Rolle | Second-stage Bootloader; kann DFU-Protokoll fortsetzen | FAKT iBSS-Strings / Architektur |
| USB | oft weiter DFU-ähnlich bis iBEC | STARKE INFERENZ |
| Nächste Host-Aktion | ggf. Nonce neu lesen → TSS erneut wenn geändert | FAKT idevicerestore |
| Dann | personalisiertes **iBEC** senden (`Firmware/dfu/iBEC.b520…`) | FAKT Manifest + Tool |

Optional (plattformabhängig, nicht HomePod-spezifisch belegt): LocalPolicy, Stage1-Components, `go`. **HYPOTHESE**/OSS für neuere iOS — HomePod-Live **UNBEKANNT**.

### B2. iBEC → Recovery-ähnlicher Zustand

| Schritt | USB / Modus | Label |
|---------|-------------|-------|
| iBEC geladen + ausgeführt | Disconnect; Reconnect typ. **Recovery `0x1281`** | FAKT OSS Erwartung; HomePod Soft-Restore historisch `0x1281` **FAKT** |
| iBEC-Aufgaben | Ramdisk/Kernel vorbereiten, Restore-Env | STARKE INFERENZ |

### B3. RestoreOS

| Schritt | Inhalt | Label |
|---------|--------|-------|
| Host lädt | RestoreRamDisk, RestoreKernelCache, RestoreDeviceTree, RestoreSEP, … | FAKT BuildManifest |
| USB | **`0x12AC`** | FAKT H-BOOT-004/006 (Finder-Restore) |
| Gerät | Darwin RestoreOS + `restored_external` / ASR / Ramrod | FAKT Strings + Host |

### B4. Abschluss → BootedOS

Flash NOR/OS/SEP → Reboot → **`0x12B0`** audioOS. **FAKT** erfolgreicher Finder-Restore-Watch.

Abbruch → typisch zurück **`0x1281`**. **FAKT** H-BOOT-003.

---

## Gesamtfluss (offiziell)

```
SecureROM DFU 0x1227
  │  TSS + personalize
  │  DFU_DNLOAD × N (0x800) + Finish
  ▼
BootROM verify → iBSS
  │  [optional re-TSS]
  │  DFU_DNLOAD iBEC (+ ggf. go)
  ▼
iBEC → Recovery 0x1281   (STARKE INFERENZ PID; Soft-Pfad FAKT)
  │  Restore images
  ▼
RestoreOS 0x12AC
  │  flash + reboot
  ▼
BootedOS 0x12B0
```

---

## Parallel: Soft-Restore ohne sichtbares DFU

Historisch am mini: `0x12B0 → 0x1281 → 0x12AC → 0x12B0`, **0× `0x1227`**. **FAKT**  
Einstieg über iBoot-Recovery, nicht BootROM — **anderer** Einstieg, gleiche späteren Stufen.

---

## Offene Messlücken (nach Soft-DFU)

1. Live-USB-Trace DFU_DNLOAD am Referenzpod  
2. PID nach iBSS vor iBEC  
3. Ob Configurator Byte-identisch zu libirecovery chunked  

Keine dieser Lücken ändert den rekonstruierten Vertrag; sie betreffen nur Empirie.
