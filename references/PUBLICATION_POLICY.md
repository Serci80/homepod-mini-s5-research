# Veröffentlichungsregel für Drittanbieter — HOMEPOD_PUBLIC_RESEARCH

**Status:** verbindlich  
**Stand:** 2026-08-16  
**Geltung:** für jedes geplante oder angelegte Verzeichnis/`HOMEPOD_PUBLIC_RESEARCH`-Repository

---

## Kernsatz

In `HOMEPOD_PUBLIC_RESEARCH` darf **ausschließlich Material landen, das von uns selbst stammt**.

Fremde Tools werden **nur referenziert**, nicht übernommen.

---

## NICHT kopieren

- fremde Repositories
- fremden Quellcode
- SDKs
- Toolchains
- Libraries
- `vendor/`-Verzeichnisse
- `venv` / `site-packages`
- Apple-Firmware (IPSW, IMG4, IM4P, personalisierte Restore-Komponenten, dyld-Caches, …)
- fremde Binaries
- Build-Artefakte fremder Projekte

---

## Erlaubt (nur eigene Arbeiten)

- eigene Quellcodes
- eigene Skripte
- Patches / Diffs (gegen externe Upstream-Versionen)
- eigene Konfigurationen
- Forschungsberichte
- Messwerte
- Logs **nach Anonymisierung**
- Hardware-Dokumentation
- Versuchsbeschreibungen
- Fotos / Grafiken, sofern selbst erstellt und bereinigt
- selbst erzeugte Pico-Firmware aus **eigenem** Code

---

## Externe Tools nur referenzieren

Für jedes externe Tool eine kurze Referenz anlegen mit:

| Feld | Inhalt |
|------|--------|
| Tool-/Projektname | z. B. macvdmtool |
| Originalprojekt | z. B. AsahiLinux |
| Original-Repository/Quelle | URL |
| verwendete Version oder Commit | soweit bekannt |
| wofür wir es verwendet haben | kurzer Zweck |
| welches Ergebnis wir damit erzielt haben | beobachtetes Ergebnis |
| welche Funktion dieses Tool für den beschriebenen Schritt bereitstellt | Rolle im Ablauf |
| unsere eigenen Änderungen | nur als separater Patch/Diff unter `patches/` |

**Keinen** fremden Sourcecode in unser Repository kopieren.

### Formulierungsmuster

- „Für diesen Schritt wurde macvdmtool verwendet.“
- „Die Apple-VDM-Kommunikation wurde mit macvdmtool untersucht.“
- „Das ursprüngliche Tool ist nicht Bestandteil dieses Repositories.“
- „Unsere Änderungen befinden sich ausschließlich unter `patches/.`“

Falls eine Funktion mit einem externen Tool grundsätzlich reproduzierbar ist: Ablauf dokumentieren und auf das externe Projekt verweisen, statt dessen Quellcode zu übernehmen.

---

## Empfohlene Repo-Struktur (bei späterer Freigabe)

```text
HOMEPOD_PUBLIC_RESEARCH/
  README.md
  THIRD_PARTY.md          # Kurzreferenzen aller externen Tools
  docs/                   # eigene Berichte, Versuchsbeschreibungen
  src/                    # nur eigener Code
  scripts/                # nur eigene Skripte
  patches/                # Diffs gegen Upstream (kein Vollclone)
  configs/                # eigene, bereinigte Konfigurationen
  measurements/           # anonymisierte Messwerte/Logs
  hardware/               # eigene HW-Doku / bereinigte Fotos
  firmware/               # nur selbst gebaute Artefakte aus eigenem Code
```

---

## Abgrenzung zu lokalen Arbeitskopien

Lokale Ordner wie `usbliter8/`, `macvdmtool/`, `PongoOS/`, `vendor/`, `pico-sdk/`, IPSW-Extrakte und Roh-Logs bleiben **Arbeitskopien**.  
Sie werden **nicht** 1:1 nach `HOMEPOD_PUBLIC_RESEARCH` gespiegelt.

Siehe auch: `HOMEPOD_PROJECT_INVENTORY.md` (Bestandsaufnahme; enthält bewusst auch Nicht-Öffentliches).

---

## Nächster Schritt

Diese Policy gilt sofort für jede Veröffentlichung.  
Anlegen und Befüllen von `HOMEPOD_PUBLIC_RESEARCH` erfolgt **erst nach ausdrücklicher Freigabe**.
