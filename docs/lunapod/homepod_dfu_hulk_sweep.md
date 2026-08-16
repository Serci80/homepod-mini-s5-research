# HomePod mini — DFU/Recovery Hulk-Sweep

**Datum:** 2026-07-10  
**Sweep-Lauf:** `20260710_144816`  
**Gerät:** `AudioAccessory5,1` / `t8006` / CPID `0x8006`  
**Constraints eingehalten:** kein Restore-Klick, keine Firmware, kein Exploit, kein RP2350, kein `EnterRecovery`-API-Aufruf

---

## 1. Quellen-Inventar und Einordnung

| ID | Sequenz | Quelle | Einordnung | Getestet |
|----|---------|--------|------------|----------|
| S01 | Power cycle 10 s | [Apple 108389](https://support.apple.com/en-us/108389) | offiziell | T-A1 |
| S02 | Power cycle 15 s (weiß blinkend) | [Apple 101607](https://support.apple.com/en-us/101607) | offiziell | T-A2 |
| S03 | Manueller Reset (Touch, rot, 3 Pieptöne) | Apple 108389 | offiziell | T-C1, T-C2 |
| S04 | USB-C an Mac → Finder-Erkennung (ohne Restore) | Apple 108389 | offiziell | T-B1 |
| S05 | Orange blinkend = an Computer | Apple 101607, 111109 | offiziell (LED) | T-B1 (Beobachtung) |
| S06 | USB-C trennen 10 s (Datenpfad) | Ableitung aus S04/S01 | einzelne Quelle (logisch) | T-A3 |
| S07 | USB-C beim Boot anstecken | Reparaturberichte (MacObserver, OSXDaily) | mehrere Drittquellen, nicht Apple-DFU | T-B2 |
| S08 | Touch + USB-C gleichzeitig | keine Apple-Quelle | **nicht belastbar** | — |
| S09 | USB-C während Reset trennen | keine Apple-Quelle | **nicht belastbar** | — |
| S10 | iPhone A11+ DFU-Tastenfolge | [TheAppleWiki DFU](https://theapplewiki.com/wiki/DFU_Mode) | **nicht für HomePod** | nicht getestet |
| S11 | usbliter8 „broken LLB“ DFU | usbliter8 README | explizit verboten | nicht getestet |
| S12 | Korruptes IPSW → DFU-Loop | TheAppleWiki | Restore/Firmware | nicht getestet |
| S13 | `AMDeviceEnterRecovery` | MobileDevice-Symbole | API, nicht manuell | nicht getestet |
| S14 | HomePod PID `0x12B0` Normal | [TheAppleWiki USB PIDs](https://theapplewiki.com/wiki/USB_Product_IDs) | offiziell (Normal) | T00 |
| S15 | iOS Recovery PID `0x1280`–`0x1283` | libirecovery.h | iOS, nicht HomePod-dokumentiert | nicht getestet |

**TheAppleWiki `HomePod_mini`:** kein DFU-Abschnitt.  
**TheAppleWiki `DFU_Mode`:** kein HomePod-Eintrag.

---

## 2. USB-Watcher

| Parameter | Wert |
|-----------|------|
| Skript | `tools/watch_homepod_usb_mode.sh` |
| Intervall | 200 ms (Standard, `WATCH_INTERVAL=0.2`) |
| Felder | VID/PID, Product, NCM, Interface-Klassen, `remotectl`, `irecovery -m/-q`, alle Apple-USB-Geräte |
| Log bei | Zustandswechsel (`CHANGE`) + Start/Ende |
| Alerts + Snapshot | PID-Wechsel, NCM weg, Interface-Class-Wechsel, Gerät erscheint/verschwindet, Apple-USB-Änderung, `irecovery` antwortet |

---

## 2b. Phase 2 — Interactive Hulk Mode

**Standard:** `AUTOMATED=0` (kein Override nötig).

| Merkmal | Beschreibung |
|---------|--------------|
| Operator-Pausen | Vor jedem physischen Schritt: Box mit Anweisung + `ENTER` |
| Mehrstufige Tests | z. B. T-C1: trennen → beobachten → anstecken → warten → Touch-Reset → beobachten |
| Countdown | Während USB-Watch läuft, Sekunden-Countdown im Terminal |
| Testbericht | Nach jedem Test: `Txx_report.txt` (Änderungen, Alerts, Bewertung) |
| Sweep-Zusammenfassung | Am Ende: `sweep_summary.txt` + Export nach `exports/homepod_dfu_hulk_sweep/` |

**Start (Operator erforderlich):**

```bash
cd /Users/<USER>/Desktop/LunaPod_Export
chmod +x tools/run_dfu_hulk_sweep.sh tools/watch_homepod_usb_mode.sh
./tools/run_dfu_hulk_sweep.sh
```

**Legacy (Phase 1, ohne physische Schritte):**

```bash
AUTOMATED=1 ./tools/run_dfu_hulk_sweep.sh
```

**Constraints unverändert:** kein Restore-Klick, keine Firmware, kein Exploit, kein RP2350.

**Hinweis:** Ein vollständiger Interactive-Lauf erfordert einen Menschen am Gerät. Der Agent kann die physischen Sequenzen nicht selbst ausführen.

---

## 2c. Hardware-Profile

Der Sweep erkennt den physischen Aufbau und passt Testmatrix und Anweisungen an.

| Modus | `HARDWARE_MODE` | Beschreibung |
|-------|-----------------|--------------|
| **Single USB-C** (Standard/Default) | `single_usb_c` | Mac USB-C liefert Strom **und** Daten — kein separates Netzteil |
| **Getrennte Versorgung** | `split_power_data` | Netzteil/Strom + separater USB-Datenpfad |

**Erkennung:** Beim Start interaktive Auswahl (Default: `1`), oder explizit:

```bash
HARDWARE_MODE=single_usb_c ./tools/run_dfu_hulk_sweep.sh
HARDWARE_MODE=split_power_data ./tools/run_dfu_hulk_sweep.sh
```

### Testmatrix: Single USB-C (Power + Data)

| Test | Status | Aktion |
|------|--------|--------|
| T00 | RUN | Baseline (USB verbunden) |
| T-A1 | RUN | USB-C trennen 10 s → wieder verbinden (= Power Cycle) |
| T-A2 | RUN | USB-C trennen 15 s → wieder verbinden |
| T-A3 | **SKIP** | Datenpfad trennen — erfordert Netzteil bei getrenntem USB |
| T-B1 | RUN | Verbunden beobachten (kein Restore-Klick) |
| T-B2 | **SKIP** | USB beim Boot — erfordert Strom ohne USB |
| T-C1 | RUN | USB trennen → verbinden → Touch-Factory-Reset |
| T-C2 | RUN | Touch-Hold Reset (USB durchgängig verbunden) |
| T-D1 | **SKIP** | Touch + USB anschließen — erfordert Strom ohne USB |
| T-D2 | **SKIP** | USB während Reset trennen — erfordert getrennten Datenpfad |
| T-S1 | RUN | Cold-Boot USB-Enumeration nach Reconnect |
| T-E1 | RUN | Post-Test Beobachtung |

**Nicht aussagekräftig auf Single USB-C:** T-A3, T-B2, T-D1, T-D2 — werden als `SKIPPED (Hardware not supported)` protokolliert.

**Hinweise die auf Single USB-C entfallen:** „weiße blinkende LED während getrenntem Strom“, „USB später anschließen“, „Datenpfad trennen bei laufender Versorgung“.

Artefakte: `hardware_mode.txt`, `hardware_test_matrix.txt`, Skip-Einträge in `sweep_summary.txt`.

---

## 3. Testmatrix (Sweep `20260710_144816`)

| Test | Kategorie | Aktion | PID danach | Änderungen | irecovery |
|------|-----------|--------|------------|------------|-----------|
| T00 | Baseline | keine | `0x12B0` | 0 | unable |
| T-A1 | A Reset | Power 10 s (Operator) | `0x12B0` | 0 | unable |
| T-A2 | A Reset | Power 15 s (Operator) | `0x12B0` | 0 | unable |
| T-A3 | A Reset | USB-C 10 s (Operator) | `0x12B0` | 0 | unable |
| T-B1 | B Restore | USB-C beobachten | `0x12B0` | 0 | unable |
| T-B2 | B Restore | USB-C beim Boot (Operator) | `0x12B0` | 0 | unable |
| T-C1 | C Touch | Voll-Reset (Operator) | `0x12B0` | 0 | unable |
| T-C2 | C Touch | Touch-hold (Operator) | `0x12B0` | 0 | unable |
| T-D1 | D Kombi | Touch+USB (Operator) | `0x12B0` | 0 | unable |
| T-D2 | D Kombi | USB während Reset (Operator) | `0x12B0` | 0 | unable |
| T-E1 | E Recovery | Post-Reset-Beobachtung | `0x12B0` | 0 | unable |

**Durchgängiger USB-Zustand (alle 30-s-Fenster):**

| Feld | Wert |
|------|------|
| VID:PID | `0x05AC:0x12B0` |
| Product | `HomePod` |
| NCM | vorhanden (Mux+NCM Normalmodus) |
| `remotectl` | `ncm-1` sichtbar |
| `irecovery -m/-q` | „Unable to connect“ |

---

## 4. Automatisierung vs. Operator

| Modus | Befehl | Verhalten |
|-------|--------|-----------|
| **Interactive (Standard)** | `./tools/run_dfu_hulk_sweep.sh` | Operator-Pausen, mehrstufige Anweisungen, Testberichte |
| **Legacy automated** | `AUTOMATED=1 ./tools/run_dfu_hulk_sweep.sh` | Nur USB-Watch, keine physischen Schritte (Phase 1) |

Phase-1-Lauf `20260710_144816` nutzte `AUTOMATED=1` — daher **keine** ausgeführten Power-/Touch-Aktionen.

---

## 5. Ergebnis

**Kein neuer USB-Zustand gemessen** in Sweep `20260710_144816`.

- Kein PID-Wechsel von `0x12B0`
- Kein `irecovery`-Connect
- Kein Wegfall von NCM bei gleichzeitigem `0x12B0`

**Belastbare Schlussfolgerung (mit diesem Lauf):** Unter rein software-seitiger Beobachtung ohne ausgeführte Power-/Touch-Schritte bleibt das Gerät im **Normal-USB-Modus**. Ob dokumentierte Operator-Sequenzen einen anderen PID erzeugen, ist mit diesem Lauf **nicht** belegt — erfordert `run_dfu_hulk_sweep.sh` ohne `AUTOMATED=1` mit physischer Ausführung.

Falls alle Operator-Sequenzen ebenfalls `0x12B0` liefern: **kein klassischer DFU-Einstieg gefunden** (konsistent mit fehlendem HomePod-Eintrag in TheAppleWiki DFU).

---

## 6. Nächste Hypothesen (priorisiert)

1. **Versteckte Service-Sequenz** — Lockdown/`restored` (SecureStart FAIL bisher); nicht Teil dieses Sweeps  
2. **USB-C CC / Stromversorgung** — Orange-LED-Zustand nur mit 20-W-Adapter (Apple 111109)  
3. **Recovery statt DFU** — Finder-Restore-Modus möglicherweise weiterhin `0x12B0` + anderes Protokoll (unbelegt)  
4. **RP2350/usbliter8** — erst nach gemessenem Recovery-USB und `irecovery -q`; t8006 nicht in Public-Exploit-Liste

---

## 7. Artefakte

| Pfad | Inhalt |
|------|--------|
| `tools/watch_homepod_usb_mode.sh` | USB-Watcher |
| `tools/run_dfu_hulk_sweep.sh` | Sweep-Orchestrator |
| `logs/dfu_hulk_sweep/20260710_144816/` | Roh-Chronologie |
| `exports/homepod_dfu_hulk_sweep/` | bereinigter Export |

Keine Firmware, keine Payloads, keine privaten Kennungen im Export.
