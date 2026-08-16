# Source Map — macvdmtool (lokal) + Protokollquellen

**Lokal analysiert:** `/Users/<USER>/Desktop/macvdmtool/`  
**Upstream-Vergleich:** [AsahiLinux/macvdmtool](https://github.com/AsahiLinux/macvdmtool) (Stand Fetch: Legacy ohne lokale Query/Perform-Gates)  
**Protokoll:** [Asahi USB-PD](https://asahilinux.org/docs/hw/soc/usb-pd/)  
**Basis-IOKit:** [osy/ThunderboltPatcher](https://github.com/osy/ThunderboltPatcher) (Header-Kommentar)

Labels: **FAKT** sofern Codezeile zitiert.

---

## 1. Architektur (Schichten)

```
CLI main/main2
  → GetUnlockKey (IOPlatformExpertDevice Name → 4CC key)
  → FindDevice (IOServiceMatching "AppleHPM", RID==0)
  → HPMPluginInstance (IOCFPlugIn → AppleHPMLib)
       Read/Write/Command UserClient
  → UnlockAce ('LOCK' / optional 'Gaid')
  → Enter DBMa ('DBMa', "\x01")
  → Command handler (dfu/serial/…)
  → DoVDM / DoVDMEx ('VDMs' + reg 0x4d RX)
  → Destructor Exit DBMa ('DBMa', "\x00")
```

**FAKT:** Transport ist **nicht** AppleUVDMUserClient, sondern **AppleHPM** / Ace SPMI-Pfad.

Primärartefakt-Pfad:  
`AppleARMPE/arm-io/…/AppleSPMIController/hpm0@C/AppleHPMARMSPMI` — **FAKT** Log.

---

## 2. Datei → Verantwortung

| Datei | Rolle |
|-------|-------|
| `main.cpp` | Gesamte State-Machine, VDM, CLI |
| `AppleHPMLib.h` | COM-Interface Read/Write/Command UUID |
| `ssops.h` | Native endian put/get für Register-Args |
| `Makefile` | Build |
| `README.md` | Upstream-Nutzung (Mac↔Mac); HomePod nicht erwähnt |

---

## 3. HPM-UserClient / Ace-Commands

| FourCC | Args | Zweck | Code |
|--------|------|-------|------|
| `'LOCK'` | uint32 unlock key | Unlock Ace | `UnlockAce` |
| `'Gaid'` | — | Reset-Versuch bei LOCK-Fail | `UnlockAce` |
| `'DBMa'` | `"\x01"` enter / `"\x00"` exit | Debug/DBMa mode | `main2` / destructor |
| `'VDMs'` | status-byte + VDM words | Sende Vendor VDM | `DoVDMEx` |
| `'DVEn'` | uint32 | Local serial enable | `DoSerial` |

Register:

| Addr | Nutzung |
|------|---------|
| `0x03` | Status-String (`APP` / `DBMa`) |
| `0x09` | Command args / result nibble |
| `0x3f` | Connection bit0; Source/Sink bit1 |
| `0x4d` | VDM RX status + payload |

**FAKT** alles `main.cpp`.

---

## 4. Headerbau / Parser

| Symbol | Funktion |
|--------|----------|
| `ClassifyVDMHeader` | ACK/NAK/BUSY via `(hdr&0xff)&0xc0` |
| `DoVDMEx` | Send, poll, parse object_count, fill `VDMResult` |
| `DoVDM` | Require ACK and `header == vdm[0]\|0x40` |
| `ParseActionList` | lo/hi uint16 from payload words |
| `PrintPacked16` / `PrintVDMResult` | Logging (lokale Erweiterung vs. Upstream) |
| `KnownActionName` | 0x0105/0106/0306/0606/4606 Labels |

---

## 5. DBMa-State-Machine

1. Read status `0x03`  
2. If ≠ `"DBMa"`: Unlock → `'DBMa'\x01` → re-read must be `"DBMa"`  
3. Run command  
4. On destroy: `'DBMa'\x00`  

**FAKT.** Primärartefakt: APP → Unlock OK → DBMa → … → Exit OK.

---

## 6. Commands 0x10 / 0x11 / 0x12

| Cmd | CLI | Sender | Perform? |
|-----|-----|--------|----------|
| 0x10 | `actions`, Teil von `probe-actions`/`dfuusb`/`perform` | `{0x5ac8010}` | nein |
| 0x11 | `action-info`, gates | `{0x5ac8011, id}` | nein |
| 0x12 | `dfu`, `reboot`, `serial`, `debugusb`, `dfuusb`, `perform` | `{0x5ac8012, …}` | **ja** |

---

## 7. Exakter DFU-Codepfad (Primärartefakt)

```
main → main2
  → … DBMa …
  → cmd == "dfu"
  → DoDFU
  → vector {0x5ac8012, 0x106, 0x80010000}
  → DoVDM → DoVDMEx
```

**FAKT** Zeilen `DoDFU` ~443–451, `main2` Branch `dfu`.

**Nicht** verwendet bei `dfu`: Action List, Action Info, generisches Packing.

---

## 8. Lokale Erweiterungen vs. Asahi Upstream

| Feature | Lokal | Upstream Asahi (Fetch) |
|---------|-------|-------------------------|
| VDM full exchange log | ja | nein (nur Fail-Header) |
| `actions` / `action-info` / `probe-actions` | ja | nein |
| `dfuusb` gated | ja | nein |
| `perform [--dry-run]` | ja | nein |
| Core `dfu` payload | identisch | identisch |

Fork-Hinweis: [hack-different/macvdmtool](https://github.com/hack-different/macvdmtool) erwähnt `actions`/`action` in README — verwandte Query-Idee; nicht byteweise mit lokalem Fork verglichen. **STARKE INFERENZ** „ähnliche Forschungsrichtung“.

---

## 9. Ungenutzte / tote / Debug-Pfade (statisch)

| Item | Bewertung | Label |
|------|-----------|-------|
| CLI `nop` | Erreichbar; nur DBMa enter/exit, kein VDM | FAKT „nahezu no-op“ |
| `writeRegister` | Definiert; kein CLI-Caller | FAKT tot bzgl. CLI |
| `AppleHPMLib` `field_40/48/50` | Undokumentiert, ungenutzt | FAKT |
| `WaitConnected` | Nur nach `reboot serial|<REDACTED_DEVICE_ID>` | FAKT bedingt tot für `dfu` |
| Asahi Doc FIXME zu Persist-Bit bei 106 | Öffentliche Unklarheit | FAKT Doc |
| `#if 0` / TODO/FIXME in lokalem `main.cpp` | Keine Treffer in Scan | FAKT (keine solchen Marker) |
| `main.cpp.bak_HOMEPOD_MACVDM_PROBE_001` | Backup vor Query-Erweiterung | FAKT |

Keine Exploit-/Payload-Generatoren im Tool. **FAKT**.
