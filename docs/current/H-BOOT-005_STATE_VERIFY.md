# H-BOOT-005 — Live-Zustandsverifikation

**Messzeit:** 2026-07-18 14:29 CEST  
**Evidence-Run:** `evidence/runs/20260718_142907_hboot005_state_verify/`  
**Referenz:** `docs/H-BOOT-004_USB_STATE_REFERENCE.md`  
**Labels:** **BELEGT** · **WAHRSCHEINLICH** · **HYPOTHESE**

---

## 0. Verdict

| Frage | Antwort | Label |
|-------|---------|--------|
| Aktueller Gerätezustand | **Klassisches iBoot-Recovery** | **BELEGT** |
| USB-PID | **`0x1281`** | **BELEGT** |
| RestoreOS `0x12AC` jetzt aktiv? | **Nein** | **BELEGT** |
| BootedOS `0x12B0` jetzt aktiv? | **Nein** | **BELEGT** |
| SecureROM DFU `0x1227`? | **Nein** | **BELEGT** |
| Unbekannter Zwischenzustand? | **Nein** — Signatur = H-BOOT-004 Recovery | **BELEGT** |
| Host-Kontext | Abgebrochener Restore (Error 9); Gerät wieder Recovery | **BELEGT** (AMP-Log) |

**Nicht** anhand der LED beurteilt.

---

## 1. Zustandsmatrix (Jetzt)

| Dimension | Befund | Label |
|-----------|--------|--------|
| **USB** | 1× Gerät · `idProduct=0x1281` · „Apple Mobile Device (Recovery Mode)“ · Config 1/1 · 2 Interfaces (0xFE/1/2 + 0xFF/255/81) · Serial CPID:8006 BDID:22 CPFM:03 IBFL:3D | **BELEGT** |
| **Bootloader** | `irecovery` → `MODE: Recovery` · PRODUCT `AudioAccessory5,1` · MODEL `b520ap` · NAME HomePod mini · NONC/SNON gesetzt · SRTG N/A | **BELEGT** = iBoot Recovery-Protokoll |
| **Software (Gerät)** | kein Darwin/audioOS (kein Lockdown) | **BELEGT** |
| **Finder** | Operator: „HomePod-Wiederherstellungsmodus“ + „benötigt zusätzliche Energie“; ggf. Doppelanzeige | UI-Texte: **BELEGT** in AMPDevices-Strings; Anzeige live: **BELEGT** (Operator) |
| **CoreDevice** | `HomePod` / UUID `BE5777EF-…` → **unavailable** | **BELEGT** |
| **MobileDevice** | Recovery-Device verbunden; kein usbmux-List; Lockdown „not connected“; RestoreOS-Session **fehlgeschlagen** | **BELEGT** |
| **LED** | nicht als Zustandsbeweis verwendet | — |
| **Stromversorgung** | USB zum Mac aktiv (Enumeration OK); Finder-Text „zusätzliche Energie“ = Host-UI „additional power **to play**“, nicht SecureROM-Wartemodus | String-Quelle **BELEGT**; ob physisch Power-Limit: **WAHRSCHEINLICH** (Mac-USB-C typisch) |

---

## 2. Prüfungen im Detail

### 2.1 USB

| Feld | Wert | Label |
|------|------|--------|
| count Apple | 1 | **BELEGT** |
| idProduct | `4737` = **`0x1281`** | **BELEGT** |
| Product | Apple Mobile Device (Recovery Mode) | **BELEGT** |
| bNumConfigurations / current | 1 / 1 | **BELEGT** |
| bcdUSB | 512 (USB 2.0) | **BELEGT** |
| USBSpeed | 3 | **BELEGT** |
| Interfaces | `@0` class 254 subclass 1 protocol 2 · `@1` class 255 subclass 255 protocol 81 | **BELEGT** |
| Mapped (H-BOOT-004) | **Recovery** | **BELEGT** |

Artefakt: `usb_summary.txt`, `usb_ifaces_snip.txt`, `ioreg_recovery_node.txt`

### 2.2 iRecovery

```
MODE: Recovery
PRODUCT: AudioAccessory5,1
MODEL: b520ap
NAME: HomePod mini
CPID: 0x8006  CPRV: 0x11  BDID: 0x22
CPFM: 0x03    IBFL: 0x3d
ECID: <REDACTED_DEVICE_ID>
SRNM: <REDACTED_DEVICE_ID>
SRTG: N/A
```

| Aussage | Label |
|---------|--------|
| Bootloader-Protokoll = Recovery (iBoot), nicht DFU | **BELEGT** |
| CPFM `0x03` = Production-Fuse | **BELEGT** (Wert); Semantik plattformüblich **WAHRSCHEINLICH** |
| getenv-Batch in diesem Run unergiebig | **BELEGT** (Negativ dieses Versuchs) |

Artefakt: `irecovery_q.txt`

### 2.3 MobileDevice / usbmux / Restore

| Kanal | Ergebnis | Label |
|-------|----------|--------|
| `pymobiledevice3 usbmux list` | `[]` | **BELEGT** |
| Lockdown | Device is not connected | **BELEGT** |
| AMP `_AMRecoveryDeviceConnected` | Recovery mode device connected | **BELEGT** |
| RestoreOS | `RestoreOS mode device disconnected` (14:24:35) | **BELEGT** |
| Fehler | `RestoreOS device removed before restored completed` · `Restore error 9` · `AMRestorePerformRestoreModeRestoreWithError failed with error: 9` | **BELEGT** |
| State Machine (Host) | `BootedOS → Recovery → RestoreOS (current)` bei **status:ERROR** | **BELEGT** — beschreibt **Host-Restore-SM**, nicht aktuellen USB-PID |
| ASR | `ASRServerHandleConnection failed: 32 (Broken pipe)` | **BELEGT** |

**Wichtig:** Host-SM kann „current: RestoreOS“ loggen, während das Gerät bereits wieder **`0x1281` Recovery** enumeriert. Gerätezustand = USB/irecovery; Host-SM = Fehlerpfad nach Abort.

### 2.4 CoreDevice

```
HomePod   <UUID>   unavailable   HomePod mini
```

Kein normales CoreDevice (kein Darwin-Tunnel). Stale Identity möglich (Name „HomePod“ statt früher „Wohnzimmer (2)“). **BELEGT** unavailable.

### 2.5 Finder — warum beide Texte?

| UI-Text (DE / EN) | Quelle | Label |
|-------------------|--------|--------|
| **HomePod-Wiederherstellungsmodus** / `HomePod Recovery Mode` | `AMPDevices.framework` … `Localizable.loctable` | **BELEGT** |
| Begleittext Recovery | „Dein Mac hat einen HomePod im Wiederherstellungsmodus erkannt. Du musst diesen HomePod wiederherstellen…“ | **BELEGT** (String) |
| **benötigt zusätzliche Energie** (Operator) | EN-Äquivalent in derselben Loctable: *„This HomePod is connected, but requires additional power **to play**.“* | String **BELEGT**; DE-Anzeige = Operator **BELEGT**; exakte DE-Zeichenkette in `strings`-Dump nicht isoliert → **WAHRSCHEINLICH** Lokalisierung derselben Key-Zeile |
| Lieferant | Finder + `com.apple.amp.devicesui` + `AMPDevicesAgent` / MobileDevice Recovery-Attach | **BELEGT** |

**Zwei Botschaften ≠ zwei Bootzustände.**

- Wiederherstellungsmodus ← USB Recovery (`0x1281`) / `AMRecoveryDevice*`. **BELEGT**
- Zusätzliche Energie ← Host-Power-UI („to **play**“), bekannt für HomePod an Mac-USB; parallel `amp.core:powermanagement` im Log. **WAHRSCHEINLICH** unabhängig vom Bootloader
- Doppelanzeige im Finder ← zweites Discovery-Objekt (z. B. Rest/Wi‑Fi) möglich; siehe H-BOOT-002/FINDER_DOUBLE. **WAHRSCHEINLICH**

Kein Beleg, dass „Energie“ SecureROM oder speziellen Wartemodus meint.

### 2.6 Logs — Gerätezustand

Chronologie (Auszug `log_amp_markers.txt`):

```
14:24:35  RestoreOS mode device disconnected
14:24:46  Recovery mode device connected
14:24:46  ERROR: RestoreOS device removed before restored completed
14:24:46  Restore error 9
14:25:33  AMRestore… failed error 9
14:25:33  State Machine … RestoreOS (current) status:ERROR
14:25:35  ASR … Broken pipe
14:26:15  Recovery mode device connected  (Reconnect)
14:29:xx  Live: USB 0x1281 + irecovery MODE Recovery
```

→ Gerät wartet im **Recovery** auf einen **erneuten Restore** durch den Host; nicht in RestoreOS, nicht in DFU.

### 2.7 Wartet der HomePod worauf?

| Hypothese | Bewertung |
|-----------|-----------|
| Nur auf USB warten (unenumeriert) | **Nein** — enumeriert **BELEGT** |
| Auf externen Strom (als Boot-Modus) | **Nicht als eigener USB-Zustand** — Power-UI ist Host-Text **WAHRSCHEINLICH** |
| Auf Restore (Host soll wiederherstellen) | **JA** — Recovery + Finder/AMP-Recovery-Strings + fehlgeschlagener Restore **BELEGT** |
| Spezieller Wartemodus / unbekannter PID | **Nein** — `0x1281` **BELEGT** |

---

## 3. Abgrenzung gegen bekannte Zustände

| Zustand | PID | Jetzt? |
|---------|-----|--------|
| BootedOS | `0x12B0` | **Nein** |
| Recovery | `0x1281` | **Ja** |
| RestoreOS | `0x12AC` | **Nein** (war kurz zuvor disconnected) |
| SecureROM DFU | `0x1227` | **Nein** |

Unbekannter Zwischenzustand: **kein Hinweis**. Alle Kanäle (USB-Name, PID, irecovery MODE, AMP Recovery-Connect, leeres usbmux) decken sich mit H-BOOT-004 Recovery.

---

## 4. Kurzfazit

Der HomePod ist **jetzt** in **klassischem Recovery (iBoot)**, USB **`0x1281`**, nach **fehlgeschlagenem/abgebrochenem Restore** (Error 9, RestoreOS removed). Finder zeigt Recovery-UI aus **AMPDevices**; „zusätzliche Energie“ ist eine **separate Power-to-play-Hostmeldung**, kein Beleg für SecureROM oder neuen Bootzustand.

**Nächster konsistenter Host-Schritt:** erneuter Finder-Restore bis Abschluss (`1281→12AC→12B0` laut H-BOOT-004) — hier nur dokumentiert, nicht ausgeführt.

---

## 5. Artefakte

| Datei | Inhalt |
|-------|--------|
| `usb_summary.txt` | PID `0x1281` |
| `irecovery_q.txt` | `MODE: Recovery` |
| `usbmux.txt` / `lockdown.txt` | leer / not connected |
| `coredevice.txt` | unavailable |
| `log_amp.txt` / `log_amp_markers.txt` | Restore error 9, Recovery connect |
| `finder_key_strings.txt` / `finder_de_strings.txt` | AMPDevices UI-Strings |
| `verdict_line.txt` | REF_COMPARE Recovery |
