# REPORT – HOMEPOD-MACVDM-PROBE-001

**Datum:** 2026-08-05  
**Host:** MacBook Air M4 (J713AP)  
**Target:** HomePod mini `AudioAccessory5,1` (direkt USB-C)  
**Tool:** `/Users/<USER>/Desktop/macvdmtool`

## Geänderte Dateien

| Datei | Änderung |
|-------|----------|
| `main.cpp` | DoVDM erweitert; Query-Befehle `actions` / `action-info` / `probe-actions` |
| `main.cpp.bak_HOMEPOD_MACVDM_PROBE_001` | Sicherung vor Änderungen (**BELEGT**) |

Unverändert belassen (Verhalten der Action-Befehle):  
`serial`, `debugusb`, `reboot`, `dfu`, `nop` — rufen weiterhin `DoVDM` auf, das bei Nicht-ACK scheitert. Zusätzlich loggen sie jetzt die volle VDM-Antwort (**Fakt:** Logging hinzugefügt; Semantik ACK-Pflicht erhalten).

## Build

```bash
cd /Users/<USER>/Desktop/macvdmtool
make
```

Erfolgreich gebaut (`macvdmtool` Binary). Compiler-Warnungen nur zu deprecated `kIOMasterPortDefault` (vorbestehend).

Ausführung erfordert root:

```bash
sudo ./macvdmtool actions
sudo ./macvdmtool action-info 0x4606
sudo ./macvdmtool probe-actions
```

## Neue CLI-Befehle (nur Query — kein Perform 0x12)

| Befehl | Gesendete VDM-Wörter | Wirkung |
|--------|----------------------|---------|
| `./macvdmtool actions` | `{0x05ac8010}` | Get Action List |
| `./macvdmtool action-info <hex>` | `{0x05ac8011, action_id}` | Get Action Info |
| `./macvdmtool probe-actions` | `0x10`, dann je ID `0x11` | List + Info-Tabelle |

**Keine** dieser Befehle sendet `0x05ac8012` (Perform Action).

## DoVDM-Protokollierung

Jeder VDM-Austausch (inkl. bestehender Befehle) gibt aus:

- alle gesendeten 32-Bit-Wörter  
- RX-Statusbyte (SOP-Nibble + Object-Count)  
- alle empfangenen 32-Bit-Wörter  
- Header, Command ID (`header & 0xff & ~0xc0`)  
- Antworttyp: **ACK** / **NAK** / **BUSY** / **UNKNOWN**  
- Payload als 32-Bit und gepackte 16-Bit-IDs  

Antworttyp-Klassifikation (**Fakt**, aus Header-Low-Byte):

| Flags (`hdr & 0xc0`) | Typ | Beispiel |
|----------------------|-----|----------|
| `0x40` | ACK | `0x05ac8052` = ACK zu Perform `0x12` |
| `0x80` | NAK | `0x05ac8092` = NAK zu Perform `0x12` |
| `0xc0` | BUSY | (Schema) |
| sonst | UNKNOWN | — |

## Beispielausgaben (Format)

Live-`sudo`-Lauf konnte in dieser Session nicht ohne Passwort ausgeführt werden. Format wie implementiert:

```text
$ sudo ./macvdmtool actions
...
Connection: Source
Status: DBMa
Get Action List (0x10) — query only
VDM send: 0x05ac8010
--- VDM exchange ---
Sent (1 word(s)):
  [0] 0x05ac8010
RX status byte: 0x.. (SOP nibble=…, object_count=…)
Received (N word(s)):
  [0] 0x05ac8050          # erwartet: ACK für 0x10
  [1] 0x........          # gepackte Action-IDs
Header:     0x05ac8050
Command ID: 0x10
Reply type: ACK
Payload as packed 16-bit IDs:
  word[1]=… -> 0x0105 [Reboot], 0x0106 [DFU/Hold]
  ...
Action list (N ID(s)):
  ID        Name
  0x0105   Reboot  ***
  0x0106   DFU/Hold  ***
  0x0306   Debug UART  ***
  0x0606   DFU USB  ***
  0x4606   Debug USB  ***
```

```text
$ sudo ./macvdmtool action-info 0x4606
Get Action Info (0x11) for action 0x4606 — query only
Known name: Debug USB
VDM send: 0x05ac8011 0x00004606
...
Reply type: ACK|NAK|…
```

Markierte bekannte IDs: `0x0105`, `0x0106`, `0x0306`, `0x0606`, `0x4606`.

## Interpretation – Fakten vs. Hypothesen

### Fakten (vom Auftrag / Vorläufen)

- Port: Connection **Source**, Status **APP**/DBMa-Pfad nutzbar.  
- `macvdmtool dfu` sandte `{0x05ac8012, 0x00000106, 0x80010000}` → **ACK/OK**, orange LED aus.  
- Danach **keine** USB-Enum (`0x1227` / `0x1281` / `0x12ac` / `0x12b0`).  
- `debugusb` → Antwortheader **`0x05ac8092`** = **NAK** für Command `0x12` (Perform) mit Action-Pfad Debug USB.  
- Tool-Erweiterung: Query `0x10`/`0x11` implementiert und gebaut; Perform-Befehle unverändert in der Semantik.

### Hypothesen

- `0x0106` DFU/Hold schaltet am HomePod mini einen Zustand, der **kein** klassisches Host-USB-Gadget (`0x1227`/…) exponiert.  
- NAK auf `0x4606` via Perform: Action nicht unterstützt, Parameter falsch, oder Zielzustand verweigert Debug-USB.  
- Action List (`0x10`) klärt, welche Actions das Gerät **meldet**; Info (`0x11`) liefert Metadaten — ohne erneutes Perform.

## Live-Ergebnis (2026-08-05 ~18:46) – action-info 0x0103

**BELEGT** (Screenshot Terminal):

```
Sent:     0x05ac8011  0x00000103
Received: 0x05ac8051  0x80000000
RX status: 0x02 (object_count=2)
Reply type: ACK
Command ID: 0x11
```

| Feld | Wert | Deutung |
|------|------|---------|
| Request | Get Action Info für **0x0103** | Query only |
| Header | `0x05ac8051` | ACK zu `0x11` |
| Payload | `0x80000000` | ein Flag-/Options-Wort; als 16-Bit: `0x0000`, `0x8000` |

**HYPOTHESE:** `0x80000000` ist ein Capability-/Flags-Feld der Action (Bit31 gesetzt), keine Action-ID-Liste. Name von `0x0103` weiterhin unbekannt (nicht in der bekannten 0x0105/0106/0306/0606/4606-Tabelle).

## Nächste sichere Schritte (Operator)

1. `sudo ./macvdmtool actions` — Action List speichern (ob 0x0103 gelistet ist).  
2. `sudo ./macvdmtool probe-actions` — Info je ID.  
3. **Kein** weiteres blindes `0x12` / `dfu` / `debugusb`, bis List/Info ausgewertet sind.  
4. Ergebnisse der Query-Läufe an diesen Report anhängen.

## Policy

- Keine Entitlement-/SIP-Bypasses.  
- Keine weiteren Perform-Action-Tests in diesem Auftrag.
