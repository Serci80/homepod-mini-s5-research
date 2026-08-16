# Action-List Origin — Wer erzeugt `0x10`?

**Frage (neu):** Nicht „welche Actions gibt es?“, sondern **wo entsteht die Liste und wer implementiert sie?**  
**Modus:** statisch (Ace-FW-RE öffentlich + Host-Pfad + lokale Artefakte). Kein Live-VDM.

Labels: **FAKT** | **STARKE INFERENZ** | **HYPOTHESE** | **UNBEKANNT**.

---

## Kurzurteil

Die Action-Liste ist **kein** Produkt von macvdmtool, AppleUVDMLib oder audioOS.  
Sie wird auf dem **Ziel-Ace** (USB-C-Port-Controller-Firmware, Cortex-M0) von der Funktion **`AppleVDM_0x10`** aus **firmware-residenten Tabellen** gebaut und als VDM-Reply `0x50` über CC/PD zurückgeschickt.

**FAKT** für Mac Ace2-Dump (t8012.dev).  
**STARKE INFERENZ** für HomePod: gleiches AppleVDM-Kommando `0x10` über denselben Host-`VDMs`-Pfad — Ace-Variante/Dump HomePod **UNBEKANNT**.

---

## Schichtendiagramm

```
┌─────────────────────────────────────────────────────────────┐
│ Host Mac                                                    │
│  macvdmtool / AppleHPMLib                                   │
│    'VDMs'  →  sendet nur Request 0x05ac8010                 │
│    erzeugt KEINE Action-IDs          FAKT                   │
│  AppleUVDM* (IECS/aUFC) — paralleler Datenkanal,            │
│    nicht der 0x10-Listen-Generator   FAKT (andere Wire)     │
└──────────────────────────┬──────────────────────────────────┘
                           │ CC / SOP*DEBUG Apple VDM
┌──────────────────────────▼──────────────────────────────────┐
│ Ziel: Ace (CD32xx-Familie)                                  │
│  PD-RX → AppleVDM dispatch                                  │
│  AppleVDM_0x10:                                             │
│    iteriert Action-Tabelle(n) in Ace-ROM/FW                 │
│    filtert per Port/Line-Mask (IterB / Data-Bits)           │
│    packt uint16 IDs high→low, zero-terminated → Reply 0x50  │
│                              FAKT (t8012 Ace2-Dump)         │
│  AppleVDM_0x11 / 0x12: Info bzw. Perform in derselben FW    │
└──────────────────────────┬──────────────────────────────────┘
                           │ bei manchen Actions (z. B. 0x0106)
┌──────────────────────────▼──────────────────────────────────┐
│ AP (t8006): Reboot / SecureROM-DFU                          │
│  implementiert NICHT die Liste                              │
│  führt Wirkung aus, die Ace anstößt   STARKE INFERENZ       │
└─────────────────────────────────────────────────────────────┘
```

---

## Was t8012.dev am Ace-Dump belegt (FAKT)

Quelle: [ACE Part 1 (Archive)](https://web.archive.org/web/20211023034503/https://blog.t8012.dev/ace-part-1/) / [rickmark Spiegel](https://blog.rickmark.me/ace-controller-secrets/).

| Befund | Label |
|--------|-------|
| Ace = eigener Cortex-M0; ROM + FW-Patch; String z. B. `CD3217 … ZACE2-J213` | FAKT |
| Handler **`AppleVDM_0x10`** in Ace-Firmware | FAKT (Decompile im Artikel) |
| Iteriert mögliche Actions (`AppleVDM_0x10_GetValue` / `NextIter`), Format wie Discover-SVIDs | FAKT |
| Tabellen/Arrays in FW (`AppleVDM_Data`, Type1-Value-Tabellen, Line-Mask-Bits) | FAKT |
| Port/Line-Filter: IterB 0…7, Bitmask in `AppleVDM_Data[i+1]` | FAKT |
| `0x11`/`0x12` rufen dieselbe Find/Iter-Logik auf | FAKT |
| SMC-FW enthielt **keine** verdächtige Mux-Logik; Mux lebt im Ace | FAKT (deren Analyse) |
| Liste kann je Ace-FW/Variante und **je Port** anders sein | FAKT (Asahi: unterschiedliche Ports → unterschiedliche Action-Sets) |

Damit ist die **Entstehungsstelle der Liste** klar: **Ace-Firmware-Tabellen + `AppleVDM_0x10`-Iterator**, nicht der Host und nicht der AP-Userspace.

---

## Was Host-Code *nicht* tut (FAKT)

| Komponente | Rolle bzgl. Action-List |
|------------|-------------------------|
| `macvdmtool` `DoActions` | Sendet `{0x05ac8010}`, parsed Reply — **Consumer** |
| `KnownActionName` | Nur lokale Namens-Labels — **keine** Liste vom Gerät |
| AppleHPM `'VDMs'` | Tunnel Host-Ace → Kabel → Ziel-Ace |
| `AppleUVDMAceInterface` / `aUFC` | UVDM-Access/Stream (lokale RE) — **anderer** Protokollkanal |

---

## Implementierer vs. Wirkung (trennen)

| Command | Wer antwortet / wer „ist“ die Semantik | Label |
|---------|----------------------------------------|-------|
| `0x10` Get List | **Ace-FW** baut Payload aus FW-Tabellen | FAKT (Mac-Dump) |
| `0x11` Get Info | **Ace-FW** (`AppleVDM_0x11` + Info-Arrays) | FAKT (Mac-Dump) |
| `0x12` Perform — Pin-Mux (UART/I2C/… ) | **Ace** muxed Leitungen | FAKT (Asahi + t8012) |
| `0x12` Perform — Debug USB `0x4606` | Ace; kann ohne laufendes OS enumerieren | FAKT Asahi |
| `0x12` Perform — Reboot/DFU `0x0105`/`0x0106` | Ace akzeptiert & signalisiert; **AP** rebootet / SecureROM | STARKE INFERENZ |
| Action-List-Inhalt auf HomePod | Ace-Produktkonfig (OTP/FW/Port) | STARKE INFERENZ; Dump **UNBEKANNT** |

**FAKT:** Eine Action **in der Liste** heißt „Ace kennt/bietet diese Action-ID an“, nicht „audioOS hat sie registriert“.

---

## HomePod-Extrapolation

| Aussage | Label |
|---------|-------|
| macvdmtool-Pfad spricht Ziel über PD/VDM an → Antwort kommt vom **Gegen-Ace** (oder Ace-äquivalenten Port-Controller) | STARKE INFERENZ |
| Exact Chip/FW-String AudioAccessory5,1 | UNBEKANNT (kein HomePod-Ace-Dump in diesem Repo) |
| Ob AP jemals die Liste patcht/erweitert zur Laufzeit | HYPOTHESE schwach; Mac-RE zeigt FW-Tabellen + Port-Masken, kein AP-Fill der 0x10-Liste |
| Unterschied Forschung vs. Referenz bei Perform-Wirkung | Gate unterhalb der Liste (USB-Transport/AP-State), nicht „fehlende List-ID“ — wenn ID in Liste und ACK kommt | STARKE INFERENZ |

---

## Nächste Forschungsfrage (abgeleitet)

Nicht: Katalog weiterer IDs.  
Sondern:

1. **Welche Ace-FW/OTP-Tabelle** filtert welche IDs am HomePod-Port?  
2. **Welche Perform-IDs** sind Ace-lokal (Mux) vs. Ace→AP (Reboot/DFU)?  
3. Liegt ein HomePod-**Ace-Firmware-Image** (UARP/Port-DFU/`USBPortController`) in IPSW/Host-Caches — ohne Gerät anzufassen?

Punkt 3 ist der nächste reine Artefakt-/IPSW-Schrittschritt.
