# Software-Durchbrüche — HomePod mini (AudioAccessory5,1 / t8006)

**Stand:** 2026-08-16  
**Gerät:** HomePod mini · CPID `0x8006` · b520ap  
**Scope:** Nur **Software-/Protokoll-Erfolge** (ohne Gehäuseöffnung). Hardware-Transport (`0x1227` / Fixture) bleibt separat.

**Legende:** **BELEGT** = Live gemessen · **IMPLEMENTIERT** = Code/Build vorhanden · **NICHT** = widerlegt oder nicht erreicht

---

## Kurzfazit

Softwareseitig gibt es mehrere echte Durchbrüche: Apple-UVDM am Mini ist **voll les- und steuerbar**, Restore-Kette bis **iBEC + `bootx`-ACK** ist **ausführbar**, und die Toolchain (macvdmtool, Tamarin-HomePod-Fork, Pongo/usbliter8-Vorbereitung) ist **angeschlossen**.  

Der **nicht** softwareseitig gelöste Engpass bleibt: Soft-DFU-ACKs erzeugen **kein** SecureROM-Gadget (`0x1227` / PWND) — das ist Transport/Zustand, nicht fehlende Action-IDs.

---

## 1. UVDM / Ace — Protokoll durchbrochen

| Durchbruch | Status | Beleg |
|------------|--------|--------|
| Get Action List `0x10` | **BELEGT** | ACK, Action-IDs am Mini |
| Get Action Info `0x11` | **BELEGT** | u. a. `0x0606` → Payload `0x01820000` |
| Perform Action `0x12` | **BELEGT** | ACK/NAK unterscheidbar (`…8052` / `…8092`) |
| DFU/Hold `0x0106` | **BELEGT** | ACK; LED-Verhalten; **kein** Host-USB-Enum |
| DFU USB `0x0606` (Info-Packing) | **BELEGT** | Perform `{0x05ac8012, 0x01820606}` → ACK; `TransportsActive` weiter nur `CC` |
| Debug USB `0x4606` | **BELEGT (Negativ)** | Perform **NAK** |
| Hub blockiert UVDM | **BELEGT** | `Failed to send VDM` mit Hub; Direktkabel OK |

**Bedeutung:** Der Ace2-Pfad (`usbc,cd3217`) am Mini spricht dieselbe Apple-VDM-Familie wie Mac/iPhone-Tools. Soft-Zustände sind **steuerbar** — USB2-Gadget ist damit **nicht** automatisch da.

---

## 2. Tooling — von Query bis HomePod-spezifischem Packing

| Durchbruch | Status | Ort |
|------------|--------|-----|
| macvdmtool: `actions` / `probe-actions` / `action-info` (ohne blindes `0x12`) | **IMPLEMENTIERT + BELEGT** | `~/Desktop/macvdmtool` |
| macvdmtool: gated `dfu` / `dfuusb` | **IMPLEMENTIERT + BELEGT** | Perform-Logs / Reports |
| Tamarin-C **HomePod-Fork** | **IMPLEMENTIERT + gebaut** | `usbliter8/vendor/tamarin-c-homepod/` |
| UF2 HomePod-Fork | **IMPLEMENTIERT** | `build/tamarin_c.uf2` · SHA256 `a7f0d7b89eca4a7a05aedb9a43534e43bc9edfe98e403b771de733cd23a352d4` |
| Menü `H` = Info→Pack→`0x0606` wie macvdmtool | **IMPLEMENTIERT** | ersetzt Stock-iPhone-PinMap als Default |

**Bedeutung:** Der belegte Soft-Pfad ist nicht mehr an einen einzelnen Mac-HPM-Client gebunden; gleiche Payloads sind auf FUSB302/Tamarin-Portierbar.

---

## 3. Restore / iBoot — weit, aber vor RestoreOS gestoppt

| Durchbruch | Status | Detail |
|------------|--------|--------|
| Recovery / iBEC `0x1281` | **BELEGT** | Session mit iBoot-Build, NONC/TSS |
| Personalisierte Upload-Kette | **BELEGT** | TrustCache, Firmwares, Ramdisk, DeviceTree, SEP, Kernel |
| `devicetree` / Komponenten Host-ACK | **BELEGT** | u. a. `rc=0` (irecovery-Pfad) |
| `bootx` Host-ACK | **BELEGT** | auch `b_request=1` getestet |
| Übergang RestoreOS `0x12AC` | **NICHT** | USB blieb durchgehend `0x1281` |

**Bedeutung:** Software kann den offiziellen Restore-**Upload**-Pfad bis inkl. `bootx` fahren. Der **Boot-Übergang** zu RestoreOS ist der offene Soft-/Gate-Punkt (Ursache UNBEKANNT).

---

## 4. Plattform-Vorbereitung (Pongo / usbliter8) — bereit, nicht live bewiesen

| Durchbruch | Status | Detail |
|------------|--------|--------|
| Pongo: `socnum 0x8006`, Soft-Skips (UART/SEP/Fuse/AES/Recfg) | **IMPLEMENTIERT** | lokal `PongoOS` |
| Pongo USB: Clock-Gate-Timeouts; Default-Compat-Pfad | **IMPLEMENTIERT** | Ausführung am Gerät **NICHT** (kein Pwned-DFU) |
| usbliter8: Boardprofil RP2350-PiZero, D+=GP6 / D−=GP7 | **IMPLEMENTIERT** | Build-002 dokumentiert |
| Live `0x1227` / PWND / Pongo-Exec am Mini | **NICHT** | Transport-Gate / kein SecureROM-Gadget nach Soft-DFU |

**Bedeutung:** Die **Software-Kette nach Code-Exec** ist vorbereitet. Der Durchbruch „Pongo läuft auf dem Mini“ steht aus, bis Stufe A (`0x1227`) physisch da ist.

---

## 5. Was bewusst **kein** Softwaredurchbruch ist

| Annahme | Ergebnis |
|---------|----------|
| Soft-`0x0106`/`0x0606` = SecureROM-DFU / Finder-USB | **widerlegt** (ACK ohne Enum) |
| Hub / Heimnetz / Safari wie jailbreak.me | **ungeeignet** für diesen Pfad |
| IPSW-Restore rein über UVDM/CC | **nicht** vorhanden |
| Tamarin/`H` allein schließt Pongo-Handoff | **überzogen** — schließt Packing/CC-Owner, nicht `0x1227` |

---

## 6. Mermaid — Soft-Stand vs. Zielkette

```mermaid
flowchart TD
    A["UVDM 0x10/0x11/0x12 BELEGT"] --> B["0x0106 / 0x0606 ACK BELEGT"]
    B --> C{"USB 0x1227 / PWND?"}
    C -->|nein bisher| X["Transport / Fixture — offen"]
    C -->|ja Ziel| D["usbliter8 t8006 IMPLEMENTIERT"]
    D --> E["Pongo t8006 IMPLEMENTIERT"]
    E --> F["audioOS / KPF — später"]

    R1["iBEC 0x1281 BELEGT"] --> R2["Uploads + bootx ACK BELEGT"]
    R2 --> R3["0x12AC NICHT erreicht"]
```

---

## 7. Ein-Satz-Wertung

**Software-Durchbruch:** Apple-UVDM und iBEC-Restore-Upload am HomePod mini sind **beherrschbar und toolfähig**; Pongo/usbliter8 sind **vorbereitet**.  
**Kein Soft-Durchbruch (noch):** der Sprung Soft-DFU → SecureROM-USB → PWND → laufendes Pongo — das bleibt an **Bus/Attach**, nicht an fehlenden Action-Bytes.

---

## Referenzen (lokal)

- `HomePod_Recovery_Research/docs/HOMEPOD_FORENSIC_MASTER_REPORT_001.md`
- `HomePod_Recovery_Research/docs/REPORT_HOMEPOD_DFUUSB_002.md`
- `HomePod_Recovery_Research/docs/T8006_RESTOREOS_BOOT_001.md`
- `macvdmtool/REPORT_HOMEPOD_MACVDM_PROBE_001.md`
- `usbliter8/vendor/tamarin-c-homepod/HOMEPOD.md`
