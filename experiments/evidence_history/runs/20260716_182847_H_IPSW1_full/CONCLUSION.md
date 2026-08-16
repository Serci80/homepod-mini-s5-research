# H-IPSW-1 — Vollständiges IPSW 23L471 (Analyse, kein Gerätetest)

**Run:** `evidence/runs/20260716_182847_H_IPSW1_full`  
**Quelle:** `/Users/<USER>/Downloads/AudioAccessory5,1_26.5_23L471_Restore.ipsw` (3.9 G, vollständig)  
**Werkzeug:** Homebrew `ipsw` 3.1.703 (neu installiert)

## Abgrenzung zu früherer IPSW-Arbeit

| | Truncated (1.4 G, Juli 15) | Full (3.9 G, diese Runde) |
|--|---------------------------|---------------------------|
| RootFS / AEA | ❌ nicht nutzbar | ✔ mount+extract via `ipsw extract --files` |
| Device-Daemons | ❌ „ausgeschöpft/fehlgeschlagen“ | ✔ `airplayd`, `mediaremoted`, dyld-dylibs |

→ Frühere Eskalationsbegründung „Binary-Analyse unmöglich“ ist für **dieses** Image **❌ widerlegt**.

---

## Befunde (Labels)

### ✔ bestätigt

1. **Kernel** enthält Literale `HostAttached`, `ExternalConnected`, `UsbPowerSink*`, `HasWiredEthernetLinkActive` (I/O-/Power-Pfad).
2. **`/usr/libexec/airplayd`** auf audioOS ist **klein (~87 KB)** — kein vollständiger Receiver; LaunchEvents matchen **USB-Geräte-Attach am Pod** (`idVendor=1452`, `idProduct=4781/4782` = `0x12AD`/`0x12AE`), nicht den Mac-als-Host-Fall.
3. **`mediaremoted` (Device)** enthält:
   - `isUsingWiredEthernet`
   - `homepodDemoMode` / `setHomepodDemoMode:`
4. **`MediaRemote.framework`** (dyld) enthält Property `_homepodDemoMode`.
5. **`AirPlayReceiver.framework`** (nur im dyld_shared_cache, ~2.4 MB extrahiert):
   - RTSP/AirTunes-Pfad: `Unverified RTSP request`, `AirTunes/%.*s`, `listeningPort`, `receiverPort`
   - Demo: `ScreenDemoMode`, `Demo mode changed`
   - **keine** Strings `HostAttached` / `TrustedHost` / `UsbPowerSink` / `isUsingWiredEthernet` / `IOUSB`

### ⚠ wahrscheinlich

- Die **USB→Consumer-Gate-Entscheidung sitzt nicht in AirPlayReceiver**, sondern **stromaufwärts** (mind. `mediaremoted` / MediaRemote-Zustand `homepodDemoMode` / `isUsingWiredEthernet`), die dann Server-Start/Browse steuern.
- `isUsingWiredEthernet` auf dem Pod korreliert semantisch mit Mac-USB-„wired“-Profil — **Kausalität zu listen(:7000) nicht aus Strings bewiesen**.

### ❓ unbekannt (nächste Analyse, kein neues Geräte-Experiment)

- Welcher Call die Property `isUsingWiredEthernet` aus USB/Lockdown/`HostAttached` speist.
- Ob `homepodDemoMode` unter Mac-USB gesetzt wird (bräuchte Live-Log oder RE der Setter-Kette).
- Ob Fremdhost dieselben Properties setzt → **H-PROP-1** (HW BLOCKED).

### ❌ widerlegt

- „Ohne vollständiges IPSW keine Device-Binary-Analyse möglich“ (für 23L471 Full-Image).

---

## Leitfrage — Eigenschaftsmatrix (Update)

| USB-Zustand / Effekt | Erforderliche Eigenschaft | Beleg |
|----------------------|---------------------------|-------|
| Gate RTSP zu unter Mac-USB | Datenhost-Enum `0x12B0` | ✔ Live-Matrix |
| Policy-Software-Kandidat | `mediaremoted` + `isUsingWiredEthernet` / `homepodDemoMode` | ✔ Strings Device-IPSW |
| RTSP-Server-Implementierung | `AirPlayReceiver` (`listeningPort` / AirTunes) | ✔ dyld-Extract |
| Direkte USB-Prüfung in AirPlayReceiver | — | ❌ nicht in Strings |
| Consumer-DFU `0x1227` | Factory/MRE? | ❓; Soft+Restore ❌ |

---

## Artefakte

- `ipsw_tool/fs/…/usr/libexec/airplayd`, `…/mediaremoted`
- `ipsw_tool/dylibs/AirPlayReceiver`, `MediaRemote`
- `ipsw_tool/dyld/` shared cache
- `strings/binaries/*.strings.txt`, `KERNEL_KEYWORD_HITS.md`
- `plists/airplayd_plist.txt`

## Infrastruktur-Gewinn

- `ipsw` CLI verfügbar
- Wiederholbarer Extrakt-Pfad dokumentiert (kein Blind-Repeat der Live-Matrix nötig)
