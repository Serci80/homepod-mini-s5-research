# CONCLUSION — method_ncm_flicker

**Run:** `evidence/runs/20260715_215409_method_ncm_flicker`  
**Frage:** Beeinflusst NCM-Link-Präsenz (en12/en13 up/down, USB bleibt stecken) den RTSP/:7000-Gate bzw. AirPlay/RAOP-Browse?

## Methode (durchgeführt)

1. Baseline-Probe (`01_baseline`) bei NCM active.
2. `ifconfig en12 down; ifconfig en13 down` — initial `sudo`/`ifconfig` → **permission denied** (kein TTY/Password). Alternativen `networksetup`/inet-delete ebenfalls denied bzw. en12/en13 **nicht** als Network Service gemappt.
3. Erfolgreich via `osascript` `do shell script … with administrator privileges`: beide Interfaces **status: inactive** (USB nicht gezogen).
4. Probe `02_ncm_down`, Hold 20s, Probe `03_ncm_down_hold`.
5. `ifconfig en12/en13 up` (gleiche Admin-Elevation), sleep 5, Probe `04_ncm_up`.

## Results (CSV)

| phase | ncm host link | CoreDevice | AP Browse | AP Resolve | RAOP Browse | RTSP :7000 ok |
|-------|---------------|------------|-----------|------------|-------------|---------------|
| 01_baseline | active | connected | 0 | 1 | 0 | **0** |
| 02_ncm_down | **inactive** | connected | 0 | 1 | 0 | **0** |
| 03_ncm_down_hold | **inactive** | connected | 0 | 1 | 0 | **0** |
| 04_ncm_up | active | connected | 0 | 1 | 0 | **0** |

Vollständige Zeilen: `comparison_rows.csv`. Summaries: `comparison_summaries.txt`.

## Gate-Antwort

### BEWIESEN: RTSP/:7000-Gate änderte sich **nicht** durch NCM down

Über Baseline → NCM down → 20s Hold → NCM up blieb `RTSP :7000 ok=0` konstant. Es gab **keinen** Übergang closed→open (noch open→closed) gekoppelt an Host-NCM-Link-Down.

### BEWIESEN: AirPlay/RAOP Browse änderte sich **nicht**

`AirPlay Browse=0`, `RAOP Browse=0`, Resolve=1, flags `0x180404` in allen vier Phasen identisch.

### BEWIESEN: CoreDevice droppte **nicht** bei NCM inactive

`xcrun devicectl`: Wohnzimmer (2) blieb `connected (no DDI)` während en12/en13 `status: inactive`. USB pid `0x12B0` / sink 500 durchgängig. CoreDevice-Transport hängt hier **nicht** an der NCM-Ethernet-Link-Präsenz der Host-ifaces.

### WAHRSCHEINLICH: Der beobachtete Gate-Zustand (RTSP geschlossen, Browse=0) ist **nicht** durch Host-NCM-Link-Präsenz bedingt

Isolation: bei kontrolliertem NCM-Flicker (USB stecken) keine Kovarianz mit RTSP/Browse/CoreDevice. Einschränkung: Probe zählt weiter `NCM ifaces=2 ioreg=1` auch bei inactive — das ist Host-iface-Zählung/ioreg, nicht „link active“. Der eigentliche Link-Flip ist durch `ifconfig … status: inactive|active` belegt.

## Nebenbefunde

- Plain `sudo ifconfig` ohne interaktives Passwort schlägt fehl; für Reproduzierbarkeit Admin-Elevation (osascript) oder NOPASSWD nötig.
- en12/en13 erscheinen **nicht** unter `networksetup -listnetworkserviceorder` → Service-Disable ist kein Ersatz für ifconfig down.
