# Roadmap — DFU → RP2350 → Rammbock

**Datum:** 2026-07-10  
**Projekt:** LunaPod_Export

„Rammbock“ = physischer RP2350/usbliter8-Exploit am Gerät (erst nach Vorbereitung).

---

## Statusübersicht

| # | Schritt | Status |
|---|---------|--------|
| 1 | CrashReporter / file_relay final prüfen | **erledigt** — Reset, 0 Bytes |
| 2 | file_relay abhaken | **erledigt** — `docs/file_relay_abgeschlossen.md` |
| 3 | DFU-Sequenz erforschen | **in Arbeit** — `docs/dfu_research_homepod.md` |
| 4 | RP2350 vorbereiten | **vorbereitet** — `hardware/usbliter8/` |
| 5 | T8006-Pfad verifizieren | **erledigt** — `docs/t8006_verification.md` |
| 6 | Rammbock (RP2350 am Gerät) | **gesperrt** bis DFU-PID + `irecovery -q` |

---

## Spur Lockdown (geschlossen)

`file_relay` liefert auf HomePod keine Plist/Antwort für `Network`, `SystemConfiguration`, `CrashReporter`.  
Nächste Software-Spur wäre `logTransfer` (derzeit SecureStart FAIL) — **nicht** Teil dieser Roadmap.

---

## Spur Hardware (aktiv)

### Schritt 4 — RP2350 vorbereiten (ohne HomePod)

- [ ] Board beschaffen (Waveshare RP2350 USB-A empfohlen, upstream)
- [ ] Pico SDK 2.2.0 + Toolchain 15.2.Rel1
- [ ] `hardware/usbliter8/clone_usbliter8.sh` ausführen
- [ ] UF2 flashen, LED-Idle testen (ohne Zielgerät)
- [ ] Optional: R13 entfernen (Waveshare USB-A Host-Fix)

### Schritt 3 — DFU (vor Rammbock)

- [ ] Restore-/Recovery-USB dokumentieren (PID, Interface)
- [ ] `irecovery -q` im Zielmodus
- [ ] DFU ≠ broken LLB (usbliter8-Vorgabe)

### Schritt 6 — Rammbock (nur wenn 3+4+5 grün)

1. Gerät im **nachgewiesenen** DFU/Recovery-USB-Modus
2. Von Mac trennen → RP2350 (GPIO12/13 D+/D−)
3. Exploit 0,7–1,2 s; Erfolg: Serial `PWND:[usbliter8]`
4. Zurück an Mac; `irecovery` / USB-Serial prüfen

**Risiko:** t8006/`0x8006` nicht in usbliter8 Public-Liste — Erfolg **unbekannt**.

---

## Referenzen

| Dokument | Inhalt |
|----------|--------|
| `docs/t8006_verification.md` | SoC-Abgleich |
| `docs/dfu_research_homepod.md` | DFU vs Restore |
| `docs/file_relay_abgeschlossen.md` | file_relay Abbruch |
| `hardware/usbliter8/README.md` | Verkabelung |
| `hardware/usbliter8/CHECKLIST.md` | Einkauf/Flash |
