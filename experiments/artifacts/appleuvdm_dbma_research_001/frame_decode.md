# Frame-Decode — Perform 0x12 / Action 0x0106 (Primärartefakt)

**Request:** `0x05ac8012` `0x00000106` `0x80010000`  
**Reply:** `0x05ac8052` `0x44440000` `0x00000000` `0x00000000` `0x00000000`  
**RX status byte:** `0x25`

Labels: **FAKT** / **STARKE INFERENZ** / **HYPOTHESE** / **UNBEKANNT**.

Endianness: Host-Werte sind little-endian `uint32_t` wie von `macvdmtool` gelesen/geschrieben (`ssops.h` `put`/`get` = native Memory-Layout). **FAKT** Tool-Pfad. USB-PD Object-Byte-Order auf dem Wire folgt Ace/`VDMs`-Transport; Tool zeigt Host-Wörter. **FAKT** Darstellung; Wire-Nibble-Detail **UNBEKANNT** ohne Trace.

Asahi: 16-Bit-Einheiten „packed **high to low**“ in 32-Bit-VDM-Wörtern. **FAKT** ([asahilinux.org/docs/hw/soc/usb-pd](https://asahilinux.org/docs/hw/soc/usb-pd/)).  
`macvdmtool` `PrintPacked16` druckt **lo, dann hi** — visuelle Reihenfolge umgekehrt zur Asahi-Kurznotation. **FAKT** Code.

---

## RX status `0x25`

| Feld | Wert | Bedeutung | Label |
|------|------|-----------|-------|
| High nibble | `0x2` | SOP-Klasse laut Tool-Kommentar (`SOP nibble`) | FAKT (Tool-Parsing); Mapping SOP''DEBUG vs. SOP'DEBUG **STARKE INFERENZ** (Asahi: DEBUG-SOP für Apple-VDM; nibble=2 passt zu SOP''-Pfad bei DFP-Host) |
| Low nibble | `0x5` | `object_count` = 5 VDM-Wörter | FAKT (stimmt mit 5 RX-Wörtern) |
| Prefix beim Senden | `(3<<4)\|vdm.size()` = `0x33` für 3 Wörter | Ace `VDMs`-Arg Byte 0 | FAKT (`DoVDMEx`) |

---

## Request-Wort [0] — `0x05ac8012`

| Bits / Feld | Wert | Bedeutung | Label |
|-------------|------|-----------|-------|
| SVID / Vendor | `0x05AC` | Apple USB-ID in VDM-Header-Form | FAKT (Asahi + Code-Konstante `0x5ac8012`) |
| Struktur | `0x5ac8000 \| cmd` | Apple Vendor Structured VDM | FAKT (Asahi) |
| Command | `0x12` | Perform Action | FAKT |
| Reply-Flags im Request | `0` (kein ACK/NAK-Bit) | Request | FAKT |

Herkunft: `DoDFU` → `{0x5ac8012, 0x106, 0x80010000}`; printf zeigt führende `0` → `0x05ac8012`. **FAKT**.

---

## Request-Wort [1] — `0x00000106`

| Feld | Wert | Bedeutung | Label |
|------|------|-----------|-------|
| Low 16 | `0x0106` | Action-ID **DFU / Hold** | FAKT (Asahi Action „106“; Tool `KnownActionName`) |
| High 16 | `0x0000` | Keine Pin-Mux-/Flag-Bits im packed Action-Word | FAKT (Wert); Semantik Flags nur im **anderen** Packing-Stil relevant |

**Unterschied generisches Packing:** `DoGenericPerform` / `dfuusb` nutzen **ein** Payload-Wort `(info & 0xffff0000) | action_id`.  
**Legacy `dfu`/`reboot`:** Action-ID und Info-Argument als **zwei** Wörter. **FAKT** Code.

Bitfelder laut Asahi für *ein* packed Action-Wort (Bits 25…16 Flags/Mask, 15…0 ID) gelten für Formen wie `0x01820606` / `0x1840306`, **nicht** für das blanke `0x00000106` + separates Arg. **FAKT** Schema; Anwendung auf Wort[1] hier: nur ID. **FAKT**.

---

## Request-Wort [2] — `0x80010000`

| Feld | Wert | Bedeutung | Label |
|------|------|-----------|-------|
| Gesamtwort | `0x80010000` | Action-Argument / Info-Echo | FAKT (Asahi: Action 106 needs `0x8001` argument from Get Action Info) |
| Als 16-Bit high-to-low | `0x8001`, `0x0000` | Info-Short `8001` + Zero-Terminator-Muster | STARKE INFERENZ (Asahi Info-Tabelle: `0106 → 8001`) |
| Herkunft im Tool | Hardcodiert in `DoDFU`, **kein** Live-`0x11` | FAKT Code |
| Live-Info auf HomePod für `0x0106` | — | In diesem Auftrag **nicht** neu abgefragt → **UNBEKANNT** für Referenzgerät; Asahi-Mac Mini **FAKT** `8001` |

Vergleich Reboot: `DoReboot` nutzt `{0x105, 0x80000000}` ↔ Asahi Info `0105 → 8000`. **FAKT**.

---

## Reply-Wort [0] — `0x05ac8052`

| Feld | Wert | Bedeutung | Label |
|------|------|-----------|-------|
| `request \| 0x40` | `0x05ac8012 \| 0x40` = `0x05ac8052` | ACK auf Command `0x12` | FAKT (Code `ClassifyVDMHeader` + `DoVDM`-Check) |
| Command ID | `(hdr & 0xff) & ~0xc0` = `0x12` | Perform | FAKT |
| Reply type | ACK (`flags == 0x40`) | Erfolg laut Protokoll | FAKT |
| NAK wäre | `0x05ac8092` | Beobachtet bei Debug-USB-Pfad (anderes Artefakt) | FAKT (Probe-001) |

---

## Reply-Wort [1] — `0x44440000` (Schwerpunkt)

### Struktur (Asahi Perform-ACK)

Perform-Antwort-Payload = **Connection/Line-State-Header** (1× uint16) + **Pin-Set-Action-IDs** (weitere uint16, zero-terminated), packed high-to-low. **FAKT** Asahi-Doku.

Für `0x44440000` (high-to-low):

| Short-Index | Wert | Rolle | Label |
|-------------|------|-------|-------|
| 0 | `0x4444` | Connection/line state header | STARKE INFERENZ (Schema Asahi; Wert HomePod-spezifisch) |
| 1 | `0x0000` | Pin-Set 0 Action | FAKT (Wert 0) |

`ConnectionState = header >> 14` → für `0x4444`: Bits 15:14 = `01` → **1** (Asahi: 1 oder 2 = standard connected, abhängig von Orientierung). **STARKE INFERENZ**.  
Untere 14 Bits = `LineState[i]` 2-Bit-Felder — Signifikanz laut Asahi „not well known“. **UNBEKANNT**.

### Was `0x4444` **nicht** ist

| Deutung | Bewertung |
|---------|-----------|
| Action-ID | **Abgelehnt** — Action-IDs liegen in *folgenden* Pin-Shorts; `0x4444` liegt im Header-Slot. Tool `KnownActionName(0x4444)` = null. **FAKT** Schema + Code |
| Magic „DD“ FourCC ohne Schema | Nur ASCII-Zufall `DD`; kein Beleg in macvdmtool. **HYPOTHESE** schwach |
| Completion-Cookie / Status-Enum unabhängig vom Line-State | Möglich nur falls Asahi-Schema hier nicht gilt — **HYPOTHESE**, schwächer als Line-State-Deutung |

### Vergleichswerte (Evidenzstärke)

| Wert (Header-Short) | Kontext | Quelle | Label |
|---------------------|---------|--------|-------|
| `0x4444` | HomePod `dfu` / 0x0106 ACK | Primärartefakt | FAKT |
| `0x444c` | HomePod `dfuusb` / 0x0606 ACK | `REPORT_HOMEPOD_DFUUSB_002.md` | FAKT |
| `0x4474` | Mac Mini diverse Performs (serial/DFU/reboot) | Asahi USB-PD Docs | FAKT (öffentliche Doku) |
| `0x4440` | Asahi Beispiel Move DFU USB | Asahi Docs | FAKT |

**FAKT:** `0x4444` kommt **nicht** als Konstante in lokalem `macvdmtool`-Quellcode vor.  
**STARKE INFERENZ:** Familie `0x44xx` = Connection/Line-State-Header, geräte-/zustandsabhängig; **nicht** Action-ID.

---

## Reply-Wörter [2]–[4] — `0x00000000` ×3

| Deutung | Label |
|---------|-------|
| Alle Pin-Set-Action-Slots leer (kein UART/USB-Mux-Echo) | STARKE INFERENZ (Asahi Pin-Map; Gegensatz dfuusb: Wort mit `0x0606`) |
| Padding bis object_count=5 | FAKT (5 Objekte geliefert); semantisch Zero = „keine Action“ **STARKE INFERENZ** |

Vergleich dfuusb HomePod: `[1]=0x444c0000 [2]=0x06060000` → high-to-low: header `0x444c`, pin0=`0`, pin1=`0x0606`. **FAKT** — passt zu Asahi „DFU USB → pin set 1“.

Vergleich Asahi DFU Mac: `5AC8052 44740000 306 0 0` → oft noch `0x0306` in Pin-Map (bestehender UART-Mux). HomePod-Primär: **keine** solchen Echo-IDs. **FAKT** Differenz.

---

## Wer antwortet?

| Schicht | Rolle beim ACK | Label |
|---------|----------------|-------|
| Host-Ace / HPM (`AppleHPM` / CD32xx) | Transport `VDMs`, Reg `0x4d` | FAKT (Host-Pfad) |
| Ziel-Port-Controller (Ace/HPM am HomePod) | Empfängt SOP\*DEBUG-VDM, formt Reply inkl. Line-State | STARKE INFERENZ (Asahi Architektur; HomePod-Chip **UNBEKANNT** exakt) |
| Laufendes audioOS / iBoot-Policy | Kann Action auslösen (Reboot nach DFU) | STARKE INFERENZ (Endzustand SecureROM) |
| SecureROM | Liefert später USB-DFU-Deskriptoren für `irecovery`; **nicht** der VDM-ACK-Absender zum Zeitpunkt des ACK | STARKE INFERENZ (ACK vor/während Transition; SecureROM spricht kein AppleUVDM-Action-Protokoll im beobachteten Host-Pfad) |

Keine Identitätsbehauptung ohne Chip-RE am Ziel: exakter Firmware-Pfad „wer baut `0x4444`“ = **UNBEKANNT**.
