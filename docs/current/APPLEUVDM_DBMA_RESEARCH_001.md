# APPLEUVDM_DBMA_RESEARCH_001

**Priorität:** MAXIMAL  
**Modus:** Nur statische Analyse — keine USB-/VDM-Sends, kein DFU/Restore, keine Schreibzugriffe aufs Gerät  
**Zielplattform:** HomePod mini · AudioAccessory5,1 · b520ap · t8006  

**Primärartefakt:** bestätigter BootedOS→DFU-Lauf 2026-08-06 16:18–16:20 UTC  
**Logdir:** `/Users/<USER>/Desktop/HomePod_DFU_Logs/20260806_181933/`  
**Kontrollartefakt:** Dry-Test `/Users/<USER>/Desktop/HomePod_DFU_Logs/20260806_202136/`  

**Nebenartefakte:**  
`artifacts/appleuvdm_dbma_research_001/{dfu_timeline,frame_decode,source_map,open_questions}.md` · `action_matrix.csv`

Jede Aussage: **FAKT** | **STARKE INFERENZ** | **HYPOTHESE** | **UNBEKANNT**.

---

## Kurzurteil

Der Schloss-Pfad Host→HomePod für Soft-DFU ist vollständig als **AppleHPM/Ace `VDMs`-Transport** + **DBMa** + **Perform Action `0x12` / Action `0x0106`** rekonstruierbar. Das Primärartefakt zeigt denselben Request wie Asahi/`macvdmtool dfu`, einen **ACK** mit Payload-Header **`0x4444`** (Connection/Line-State — **nicht** Action-ID), und ≈2 s später **SecureROM-DFU** (`MODE: DFU`, CPID `0x8006`, PRODUCT/MODEL bestätigt).  

**FAKT Endzustand:** nicht Recovery (`0x1281`), nicht BootedOS-Mux (`0x12B0`).

---

## 1. Zeitachse (Pflicht)

Siehe detailliert: [`artifacts/appleuvdm_dbma_research_001/dfu_timeline.md`](../artifacts/appleuvdm_dbma_research_001/dfu_timeline.md).

| Phase | Zeit UTC | Kern | Label |
|-------|----------|------|-------|
| BootedOS + AppleUVDM | 16:18:58, 16:19:31 | UDID, ProductType, UVDM true | FAKT |
| Perform einmal | 16:19:33 → 16:20:07 | Admin → `macvdmtool dfu` | FAKT |
| HPM/APP→Unlock→DBMa | ⊆16:20:07 | Source, APP, LOCK OK, DBMa | FAKT |
| VDM 0x12 / 0x0106 | ⊆16:20:07 | TX 3 Wörter, RX ACK 5 Wörter | FAKT |
| USB/SecureROM | 16:20:09 | `irecovery` MODE DFU | FAKT |
| Dry-Test | 18:21:36 | kein idevice, UVDM false, kein dfu | FAKT |

**ACK→irecovery (~2 s):** Soft-Reset + USB-Reenumeration als SecureROM-DFU. **STARKE INFERENZ.** Feinkörnige Teilzeiten **UNBEKANNT**.

---

## 2. Frame-Struktur

Volldecode: [`frame_decode.md`](../artifacts/appleuvdm_dbma_research_001/frame_decode.md).

### Request (FAKT Log = FAKT `DoDFU`)

| Wort | Hex | Bedeutung |
|------|-----|-----------|
| 0 | `0x05ac8012` | Apple VDM Perform (`0x5ac8000\|0x12`) |
| 1 | `0x00000106` | Action-ID `0x0106` DFU/Hold |
| 2 | `0x80010000` | Info-Argument `0x8001` (Asahi Get-Info; Tool hardcodiert) |

**Warum 3 VDOs?** Legacy-Zwei-Wort-Payload (ID + Arg), analog `reboot` (`0x0105`+`0x80000000`). **FAKT** Code + Asahi.

**vs. generisch / `0x0606`:** ein packed Wort `(info_hi)\|id`, z. B. `0x01820606`. **FAKT**.

### Reply (FAKT Log)

| Wort | Hex | Bedeutung |
|------|-----|-----------|
| 0 | `0x05ac8052` | ACK = Request\|`0x40` |
| 1 | `0x44440000` | Line-State-Header-Short `0x4444` + pin0=`0` (Asahi packing high→low) |
| 2–4 | `0` | leere Pin-Map-Slots |

RX `0x25`: object_count=5. **FAKT**.

---

## 3. `0x44440000` / `0x4444` — Evidenzranking

| Rang | Erklärung | Label |
|------|-----------|-------|
| 1 | **Connection/Line-State-Header** der Perform-ACK-Payload (Asahi: erster uint16; `ConnectionState<<14` \| LineStates). HomePod-Wert `0x4444`; Mac-Beispiele oft `0x4474`; HomePod-`0x0606`-ACK `0x444c` | STARKE INFERENZ (Schema FAKT Asahi; Zuordnung Wert→Schema STARKE INFERENZ) |
| 2 | Teil einer `0x44xx`-Zustandsfamilie, geräteabhängig | STARKE INFERENZ |
| 3 | ASCII „DD“ / Magic / Cookie | HYPOTHESE (schwach; kein Code-Beleg) |
| — | **Action-ID `0x4444`** | **Abgelehnt** (FAKT: falscher Slot; kein `KnownActionName`) |

**FAKT:** `0x4444` kommt im lokalen macvdmtool-Quellcode **nicht** vor.  
**FAKT:** Tool-Druck `-> 0x0000, 0x4444` ist lo/hi-Reihenfolge — Asahi liest high-first → Short `0x4444` zuerst.

---

## 4. Action `0x0106` vollständig

| Aspekt | Inhalt | Label |
|--------|--------|-------|
| Name | DFU/Hold (Tool); „DFU / hold mode“ (Asahi) | FAKT |
| Info | `0x8001` → Perform-Arg `0x80010000` | FAKT Asahi Mac; Tool hardcodiert FAKT; HomePod Live-0x11 diesmal UNBEKANNT |
| CLI-Pfad | `macvdmtool dfu` → `DoDFU` → `DoVDM` | FAKT |
| Wirkung Referenzpod | SecureROM DFU (`irecovery`) | FAKT Primärartefakt |
| Wirkung Forschungspod (älter) | ACK, oft ohne USB-Enum | FAKT ältere Reports |
| vs `0x0606` | Mux DFU-USB auf D+/D−; anderes Packing; am CC-only-Pod kein Enum | FAKT dfuusb_002 |

Asahi: funktioniert „properly“ wenn Host DFP / Target UFP-Kontext — Host-Log zeigt Connection **Source**. **FAKT** Host-Rolle Source; Target-Datenrolle **STARKE INFERENZ** UFP-ähnlich im PD-Sinne.

---

## 5. Wer antwortet? (Identitäten)

| Komponente | Belegte Rolle |
|------------|---------------|
| Host HPM/Ace | Sendet/empfängt über `'VDMs'`, Reg `0x4d` — **FAKT** |
| Ziel Ace/PD-Stack | Baut VDM-ACK inkl. Line-State — **STARKE INFERENZ** |
| audioOS/iBoot | Nimmt DFU-Action an → Reboot — **STARKE INFERENZ** (BootedOS vorher FAKT) |
| SecureROM | Nach Reenumeration USB-DFU für `irecovery` — **FAKT** Endzustand; **nicht** VDM-ACK-Quelle zum ACK-Zeitpunkt — **STARKE INFERENZ** |

Chip-ID am HomePod: **UNBEKANNT**.

---

## 6. Kontrollartefakt Dry-Test

| Beobachtung | Label |
|-------------|-------|
| `idevice_id` leer, AppleUVDM false, kein Perform | FAKT |
| Passt zu SecureROM-DFU (kein usbmux/`0x12B0`) oder fehlendem Gerät | STARKE INFERENZ |
| Erkennung BootedOS: `idevice_id` + ProductType + AppleUVDM | FAKT (App-Logik im Lauf) |
| Erkennung SecureROM-DFU: `irecovery -q` (MODE DFU) | FAKT Primärlauf |
| HPM/DBMa in DFU | UNBEKANNT (Dry-Test ohne sudo/dfu/irecovery) |

---

## 7. macvdmtool — statische Architektur

Siehe [`source_map.md`](../artifacts/appleuvdm_dbma_research_001/source_map.md).

- **Transport:** AppleHPMLib UserClient (nicht AppleUVDMLib) — **FAKT**  
- **DBMa:** Status `APP`→`LOCK`→`DBMa\x01` … `DBMa\x00` — **FAKT**  
- **0x10/0x11/0x12:** List / Info / Perform — **FAKT** (+ Asahi)  
- **Lokale Extra-CLI:** `actions`, `action-info`, `probe-actions`, `dfuusb`, `perform` — **FAKT** vs. schlankerem Asahi-Upstream  
- **Tote/nahe Pfade:** `nop`, ungenutztes `writeRegister`, undokumentierte Lib-Felder — **FAKT**

---

## 8. Action-Matrix

CSV: [`action_matrix.csv`](../artifacts/appleuvdm_dbma_research_001/action_matrix.csv).

Bekannte Tool-Namen: `0x0105` Reboot, `0x0106` DFU/Hold, `0x0306` Debug UART, `0x0606` DFU USB, `0x4606` Debug USB.  
Asahi listet zusätzlich u. a. `0x0103`, `0x0206`, `0x0301`, `0x0803`, `0x0809` — HomePod-Support außerhalb Live-Listen **teilweise UNBEKANNT**.

---

## 9. Externe Quellen (Vergleich)

| Quelle | Beitrag | Label |
|--------|---------|-------|
| [Asahi USB-PD](https://asahilinux.org/docs/hw/soc/usb-pd/) | Cmd 0x10–0x12, Action 106 Payload, ACK Line-State-Schema, Pin-Sets | FAKT Doku |
| [AsahiLinux/macvdmtool](https://github.com/AsahiLinux/macvdmtool) | Identisches `DoDFU`-Triplet | FAKT |
| [hack-different/macvdmtool](https://github.com/hack-different/macvdmtool) | Fork mit actions-CLI | FAKT README |
| [AsahiLinux/vdmtool](https://github.com/AsahiLinux/vdmtool) | Arduino/FUSB302 Samples inkl. ACK `44740000` | FAKT |
| t8012.dev Ace-Blog (archiviert, Asahi-Referenz) | Ace-Hintergrund | FAKT Zitat Asahi |
| Lokale Reports Probe-001 / DFUUSB-002 / Forensic Master | HomePod Live ACK/NAK/Enum-Negativ | FAKT Artefakte |
| USB-PD Spec SOP\*DEBUG | Apple nutzt unübliche SOP-DEBUG-Tokens | FAKT Asahi |

Keine öffentliche Spezifikation gefunden, die `0x4444` am HomePod wörtlich nennt — Einordnung über Asahi-Schema. **STARKE INFERENZ**.

---

## 10. Abgrenzung Gerätezustände (Pflicht)

| Zustand | Merkmal | Primärartefakt |
|---------|---------|----------------|
| BootedOS | usbmux / typ. `0x12B0`-Kontext; `idevice_id` | vor DFU **FAKT** |
| Recovery | typ. `0x1281` | **nicht** gesehen |
| SecureROM DFU | `irecovery` MODE DFU; CPID `0x8006` | ab 16:20:09 **FAKT** |

`result.json`: `"irecoveryModeDFU": true`, `"product": "AudioAccessory5,1"`, `"model": "b520ap"`, `"cpid": "0x8006"`. **FAKT**.

---

## 11. Wo entsteht die Action-Liste? (Fokuswechsel)

Nicht Katalog „welche IDs?“, sondern **Entstehungsort**: Ace-Firmware-Handler `AppleVDM_0x10` + FW-Tabellen/Port-Masken — Host und AP erzeugen die Liste nicht.

Detail: [`action_list_origin.md`](../artifacts/appleuvdm_dbma_research_001/action_list_origin.md).

## 12. Offene Fragen

[`open_questions.md`](../artifacts/appleuvdm_dbma_research_001/open_questions.md).

---

## 13. Mission-Status

| Anforderung | Status |
|-------------|--------|
| Zeitachse | erfüllt |
| Frame-Decode inkl. `0x4444` / `0x0106` | erfüllt |
| ACK-Timing | erfüllt (2 s-Fenster) |
| Antwortende Schichten | erfüllt (mit Label-Grenzen) |
| Dry-Test | erfüllt |
| macvdmtool-Statik + Actions + tote Pfade | erfüllt |
| Externe Quellen | erfüllt |
| Kein Gerätezugriff | eingehalten |

**Schloss verstanden, ohne das Gerät anzufassen:** Host-Ace/DBMa/`VDMs` öffnet die Perform-Tür; Action `0x0106`+`0x80010000` ist der Schlüssel; ACK bestätigt Annahme auf PD/Ace-Ebene; SecureROM-DFU ist die Folge hinter der Tür — verifiziert per `irecovery`, nicht per VDM-Payload-Magic.
