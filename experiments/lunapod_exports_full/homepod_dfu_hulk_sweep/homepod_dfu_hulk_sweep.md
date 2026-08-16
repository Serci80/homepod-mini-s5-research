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
| Intervall | 250 ms |
| Felder | VID/PID, Product, NCM, Interface-Klassen, `remotectl`, `irecovery -m/-q` |
| Log bei | Zustandswechsel + Start/Ende |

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

Lauf mit `AUTOMATED=1`: USB-Überwachung für **alle** Test-IDs; **keine** physische Power-/Touch-Aktion durch den Agenten.

Operator-Pfad (empfohlen für echte Sequenz-Ausführung):

```bash
./tools/run_dfu_hulk_sweep.sh   # ohne AUTOMATED=1 — 15 s Fenster pro Schritt
```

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
