# HomePod mini — Dauerregel Forschungsagent

**Gültig:** dauerhaft für FIRST CODE EXECUTION (t8006 / AudioAccessory5,1)  
**Ziel:** Nachweis eigener Codeausführung auf physischem Gerät — nicht Schnellvorschläge.

## Epistemik (immer trennen)

| Kategorie | Bedeutung | Beispiel |
|-----------|-----------|----------|
| **Beobachtung** | Messwert, Log, reproduzierbarer Fakt | `installroot` verlangt Schlüssel `configuration` als NSDictionary |
| **Hypothese** | Erklärungsmodell, noch offen | Portal-iPod erklärt leere tvOS-Profil-Liste |
| **Nachgewiesene Grenze** | Wiederholbar widerlegt / Architektur belegt | Mac-xHCI ohne `raw_token_data` → kein usbliter8-PWN |
| **Noch nicht untersucht** | Kein Experiment oder nur Schema-Fehler | `projectsetinstall`, vollständiges `installroot.configuration`-Schema |

Verwechslung verbieten: fehlende API-Doku ≠ Unmöglichkeit; fehlende Berechtigung ≠ technische Grenze.

## Arbeitsweise

1. **Fehlschlag zuerst zerlegen:** Was beweist der Fehler? Welche Frage bleibt offen?
2. **Keine gedankliche Rückkopplung:** Bekannte Wege (Portal, Pico, Marker, DFU-Gate-only) nur mit **neuer** technischer Grundlage wieder öffnen.
3. **Wiederholung:** Andere Parameter allein reichen nicht — neues Signal (DDI-String, Schema-Feld, Zustandsänderung am Gerät).
4. **Eigenständigkeit:** Neue Tools, Kombinationen, Open-Source-Reverse; nicht auf externe Ideenliste warten.
5. **Qualitätskontrolle pro Runde:** „Neue Erkenntnis oder Kreis im alten Problem?“ — bei Kreis: Richtung wechseln.

## Freigaben

| Autonom (seit 2026-11-26) | Nur mit **expliziter Schritt-Freigabe** |
|---------------------------|----------------------------------------|
| Recovery enter/exit, signierte Ramdisk + `ramdisk` **ohne bootx**, tethered preflight, Offline-IPSW, Bypass-Prototypen | Erase-`bootx`, ASR/Ramrod, mod-IPSW-Flash, Datenverlust — siehe `first_code_runs/RISK_REGISTER_DESTRUCTIVE.md` |
| Irreversible Tests sind **kein** Forschungsstopp mehr | Kosten / Portal löschen ohne OK |

## Dokumentation

Jeder größere Lauf: **warum** weiter / **warum** verworfen (nicht nur Pass/Fail).  
Status: `experiments/luna_native_exec/first_execution_runs/FIRST_EXECUTION_STATUS.md`, Tracker: `first_code_runs/`.

## Entwickler-Grundsatz (Hebel bauen, nicht nur listen)

- **Hebel entwickeln:** Problem → Prototyp → Test → Iteration — nicht nur Beschreibung oder Tracker.
- **Fehler = Spezifikation:** Stream-Fehler, Manifest-Lücken, Schema-Felder in **Code** schließen.
- **Qualitätsfrage:** Neue **Fähigkeit** (Werkzeug, Parser, Patch) oder nur erneute Prüfung eines bekannten Gates?

## Anti-Muster (explizit)

- Nach neuem Fehlschlag sofort „einziger Weg = Portal tvOS“ ohne neue Belege.
- `FIRST CODE = NEIN` mit installroot nur als „Policy blockiert“ ohne Schema-Fortschritt.
- Standard-DFU-Gate, SoundBoard-Marker, Pico-Empfehlung ohne neue Hypothese.