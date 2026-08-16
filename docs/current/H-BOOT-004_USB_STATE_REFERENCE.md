# H-BOOT-004 — Referenz: experimentell bestätigte USB-Zustände (HomePod mini)

**Status:** KANONISCHE REFERENZ  
**Gerät:** HomePod mini · `AudioAccessory5,1` · Board `B520AP` / `b520ap` · CPID `0x8006` · BDID `0x22`  
**VID:** `0x05AC` (Apple)  
**Stand:** 2026-07-18  

**Regel:** Nur experimentell bestätigte Fakten. Keine Spekulation.  
Neue USB-Befunde gelten erst, wenn ein **neuer PID** oder ein **anderweitig nachweisbarer Zustand** gegenüber dieser Referenz auftritt.

Verwandt: `docs/H-BOOT-003_POST_RESTORE_ABORT.md` · `docs/USB_BOOTEDOS.md` · `docs/H_DFU4_CONSUMER_DFU.md`

---

## 1. Kanonische Zustandsmatrix

| Zustand | idProduct | USB Product Name (typisch) | experimentell bestätigt | SecureROM-DFU-Forschung |
|---------|-----------|----------------------------|-------------------------|-------------------------|
| **BootedOS** | `0x12B0` | HomePod | **JA** | Referenz-Normalbetrieb |
| **Recovery** | `0x1281` | Apple Mobile Device (Recovery Mode) | **JA** | iBoot; ≠ DFU |
| **RestoreOS** | `0x12AC` | HomePod (während Finder-Restore) | **JA** | Zwischenphase Restore |
| **SecureROM DFU** | `0x1227` | Apple Mobile Device (DFU Mode) | **NEIN** (0 Treffer in Watches) | Zielzustand; nicht erreicht |

**Referenz-PIDs ab sofort:** `0x12B0` · `0x1281` · `0x12AC`  
Jeder zukünftige Test (OTG-Splitter, RP2350, USB-Timing) ist gegen diese drei zu vergleichen.

---

## 2. Experimenteller Verlauf (Phasen)

### Phase 1 — Normalbetrieb (BootedOS)

| Feld | Wert | Status |
|------|------|--------|
| idProduct | `0x12B0` | **BELEGT** |
| Finder | erkennt HomePod | **BELEGT** |
| usbmux | erkennt HomePod | **BELEGT** |
| CoreDevice | verfügbar (`connected`, oft no DDI) | **BELEGT** |
| OS | HomePodOS / audioOS **26.5** · Build `23L471` | **BELEGT** |
| ProductType | `AudioAccessory5,1` | **BELEGT** |
| LED | normal (Betrieb) | **BELEGT** (Operator) |

**Evidence:** `evidence/runs/20260718_122231_finder_double_homepod/`  
(`usb.txt`, `mux.txt`, `coredevice.txt`)

### Phase 2 — Finder Restore gestartet (RestoreOS)

| Feld | Wert | Status |
|------|------|--------|
| idProduct | `0x12AC` | **BELEGT** |
| Restore | aktiv | **BELEGT** |
| Finder | zeigt Wiederherstellung | **BELEGT** (Operator) |
| USB | bleibt aktiv | **BELEGT** |

**Evidence (PID-Watch während Restore):**  
`evidence/runs/20260716_175927_G3_restore_dfu/` + `evidence/runs/20260716_180016_dfu_pid_watch/`  
Timeline: `0x12B0` → `0x1281` → `0x12AC` (~5,4 min) → `0x12B0`  
Counts: `16406× 0x12AC`, `375× 0x1281`, `24274× 0x12B0`, `0× 0x1227`

### Phase 3 — Restore absichtlich unterbrochen → Recovery

| Feld | Wert | Status |
|------|------|--------|
| idProduct | `0x1281` | **BELEGT** |
| irecovery | `MODE: Recovery` | **BELEGT** |
| usbmux | leer / kein Lockdown | **BELEGT** |
| CoreDevice | `unavailable` | **BELEGT** |
| Finder | erkennt Recovery-Gerät | **BELEGT** |
| LED | aus | **BELEGT** (Operator) |
| AMP | Recovery connect + ASR broken pipe | **BELEGT** |

**Evidence:** `evidence/runs/20260718_131209_hboot003_post_restore_abort/`  
Analyse: `docs/H-BOOT-003_POST_RESTORE_ABORT.md`

### Phase 4 — Testpads (nur Beobachtung)

| Feld | Wert | Status |
|------|------|--------|
| Beobachtung | Berühren eines bestimmten goldenen Pads ändert reproduzierbar die LED | **BEOBACHTUNG** |
| Funktion des Pads | unbekannt | — |
| Zusammenhang Bootzustand | unbekannt | — |

**Keine Schlussfolgerung.** Siehe `docs/H-BOOT-002_GOLDEN_TESTPADS.md` (Inventar ohne Pinout).

---

## 3. Begleitmerkmale je Referenz-PID

| Merkmal | `0x12B0` BootedOS | `0x1281` Recovery | `0x12AC` RestoreOS |
|---------|-------------------|-------------------|---------------------|
| Finder | HomePod / Sync-UI | Recovery-Gerät, Restore möglich | Wiederherstellungs-Fortschritt |
| usbmux list | ≥1 Eintrag | typisch leer | Restore-Kanal (nicht normales audioOS-Mux) |
| Lockdown | ja | nein | Restore-Protokoll, nicht normales Lockdown |
| CoreDevice | connected (oft no DDI) | unavailable | nicht als BootedOS |
| irecovery `MODE` | n/a (nicht Recovery-Protokoll) | `Recovery` | n/a / Session-abhängig |
| LED | an / Animation möglich | oft aus | Session-abhängig; nicht als Normal-UI belegt |

Alle Zeilen: **BELEGT** durch Phasen 1–3 und/oder G3-Watch + H-BOOT-003.

---

## 4. Belegte Erkenntnisse (Kurz)

- Finder kann Recovery anzeigen. **BELEGT**
- LED aus ist mit Recovery vereinbar. **BELEGT**
- usbmux/Lockdown arbeiten im normalen Bootzustand (`0x12B0`); in Recovery typisch nicht. **BELEGT**
- CoreDevice verschwindet in Recovery (`unavailable`). **BELEGT**
- `irecovery -q` identifiziert Recovery eindeutig (`MODE: Recovery`). **BELEGT**
- Erfolgreicher Finder-Restore: `0x12B0` → `0x1281` → `0x12AC` → `0x12B0`. **BELEGT**
- Abgebrochener Restore endet in `0x1281`, nicht in einem neuen PID. **BELEGT**
- `0x1227` in Soft-/Restore-/Coldboot-Watches: **0 Treffer**. **BELEGT** (Negativ)

---

## 5. Offene Fragen (Forschung)

1. Existiert vor `0x12B0` ein kurzer USB-Zustand (Sub-Frame / `none`-Lücken)?
2. Lässt sich `0x1227` reproduzierbar erreichen?
3. Welche Funktion besitzen die goldenen Testpads?
4. Existiert ein dokumentierter Hardware-Trigger für SecureROM-DFU (MRE/SWD)?
5. Welche Rolle spielen CC, VBUS und USB-Timing beim Übergang nach SecureROM?

---

## 6. Messprotokoll (Befehle)

Umgebung: Projekt-venv  
`source tools/env_mobile.sh`

### 6.1 USB-PID (alle Phasen)

```bash
# Kurzüberblick Apple-Geräte
python3 - <<'PY'
import subprocess, re
out = subprocess.check_output(["ioreg","-p","IOUSB","-l","-w0"], text=True, errors="replace")
for b in re.split(r"\+-o\s+", out):
    mvid = re.search(r'"idVendor"\s*=\s*(\d+)', b)
    if not mvid or int(mvid.group(1)) != 0x05AC: continue
    mpid = re.search(r'"idProduct"\s*=\s*(\d+)', b)
    mprod = re.search(r'"USB Product Name"\s*=\s*"([^"]*)"', b)
    pid = int(mpid.group(1)) if mpid else -1
    print(f"idProduct=0x{pid:04X} product={mprod.group(1) if mprod else '?'}")
PY
```

Optional:

```bash
ioreg -p IOUSB -l -w0 | less
system_profiler SPUSBDataType
```

### 6.2 BootedOS (`0x12B0`)

```bash
pymobiledevice3 usbmux list
pymobiledevice3 lockdown info   # oder Kurz-Keys
xcrun devicectl list devices
```

### 6.3 Recovery (`0x1281`)

```bash
irecovery -q
# Erwartung: MODE: Recovery · PRODUCT: AudioAccessory5,1 · MODEL: b520ap
pymobiledevice3 usbmux list          # typisch []
xcrun devicectl list devices         # HomePod unavailable
```

AMP-Log (Abort/Recovery):

```bash
log show --last 60m --predicate 'process == "AMPDevicesAgent"' --style compact
# Marker: _AMRecoveryDeviceConnected / ASRServerHandleConnection
```

### 6.4 RestoreOS (`0x12AC`)

Während Finder „Wiederherstellen“: denselben USB-PID-Poll wie §6.1 in Schleife (historisch 50 ms).  
Operator-Cue: `evidence/runs/20260716_175927_G3_restore_dfu/OPERATOR_FINDER.txt`

### 6.5 DFU-Negativkontrolle

Jeder PID-Watch muss `0x1227` mitzählen. Referenz-Negativ: `evidence/runs/20260716_180016_dfu_pid_watch/pid_counts.txt` → `0` Zeilen `0x1227`.

---

## 7. Anhang — Evidence-Zuordnung

### 7.1 Phase 1 — `0x12B0`

| Artefakt | Pfad |
|----------|------|
| USB-PID | `evidence/runs/20260718_122231_finder_double_homepod/usb.txt` |
| usbmux + Lockdown | `…/mux.txt` |
| CoreDevice | `…/coredevice.txt` |
| Auszug | `device pid=0x12B0 name=HomePod` · ProductType `AudioAccessory5,1` · Version `26.5` · CoreDevice `connected (no DDI)` |

### 7.2 Phase 2 — `0x12AC`

| Artefakt | Pfad |
|----------|------|
| CONCLUSION / Timeline | `evidence/runs/20260716_175927_G3_restore_dfu/CONCLUSION.md` |
| PID-Counts | `evidence/runs/20260716_180016_dfu_pid_watch/pid_counts.txt` |
| Poll-Rohdaten | `…/poll.csv` |
| Operator | `…/G3_restore_dfu/OPERATOR_FINDER.txt` |
| Auszug Counts | `16406 0x12AC` · `0` × `0x1227` |

### 7.3 Phase 3 — `0x1281`

| Artefakt | Pfad |
|----------|------|
| USB summary | `evidence/runs/20260718_131209_hboot003_post_restore_abort/usb_apple_summary.txt` |
| ioreg | `…/ioreg_recovery.txt` |
| irecovery | `…/irecovery_q.txt` → `MODE: Recovery` |
| usbmux | `…/usbmux_list.txt` |
| CoreDevice | `…/coredevice.txt` |
| AMP | `…/log_amp.txt` |
| Bericht | `docs/H-BOOT-003_POST_RESTORE_ABORT.md` |

### 7.4 Screenshots

Operator-Screenshots (Finder BootedOS / Restore / Recovery) gehören in:

`evidence/runs/<RUN>/screenshots/`

Solange keine Dateien abgelegt sind: UI-Zustände sind über Operator-Protokoll + USB/AMP-Logs belegt; Screenshot-Ablage bei Bedarf nachziehen.

### 7.5 Beispielausgaben (Auszüge)

**BootedOS USB** (`usb.txt`):

```
device pid=0x12B0 name=HomePod loc=17825792
count=1
```

**Recovery irecovery** (`irecovery_q.txt`):

```
MODE: Recovery
PRODUCT: AudioAccessory5,1
MODEL: b520ap
NAME: HomePod mini
```

**Recovery USB** (`usb_apple_summary.txt`):

```
idProduct=0x1281 product=Apple Mobile Device (Recovery Mode)
```

---

## 8. Empfehlung (verbindlich für Folgearbeit)

1. Diese Datei ist die **USB-Zustandsreferenz** für BootROM-/DFU-Forschung.  
2. Referenz-PIDs: **`0x12B0` · `0x1281` · `0x12AC`**.  
3. Nur ein **neuer PID** oder ein **neu nachweisbarer Zustand** = neuer Forschungsbefund.  
4. `0x1227` bleibt **unbestätigt** bis positiver Evidence-Run.  
5. Phase-4-Pad: nur beobachten/dokumentieren, keine Boot-Schlussfolgerung ohne Pinout + PID-Korrelation.
