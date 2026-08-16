# HomePod mini / S5 Research

Öffentliche, anonymisierte Sammlung eigener Forschung am HomePod mini.

Dieses Verzeichnis enthält ausschließlich eigene Dokumentation, Messungen, Skripte, Quelltexte und Patches. Externe Projekte, SDKs, Toolchains, Apple-Firmware und fremde Binärdateien sind nicht enthalten. Externe Werkzeuge werden in [`THIRD_PARTY.md`](THIRD_PARTY.md) referenziert; lokale Änderungen daran liegen ausschließlich unter [`patches/`](patches/).

## Statuskennzeichnung

- **CONFIRMED** — durch einen gespeicherten Lauf, USB-Zustand, Tool-Output oder reproduzierbare statische Analyse belegt.
- **EXPERIMENTAL** — implementiert oder untersucht, aber nicht stabil bzw. nicht vollständig am Zielgerät bestätigt.
- **FAILED** — ausgeführt, Zielzustand nicht erreicht oder Hypothese widerlegt.
- **UNKNOWN** — Datenlage reicht für eine belastbare Aussage nicht aus.

## Projektziel

Langfristiges Ziel ist kontrollierte Codeausführung auf dem HomePod mini, um die Plattform und ihre Hardware für eigene Forschung und spätere lokale Anwendungen zu untersuchen. Der geplante technische Pfad ist:

```text
SecureROM DFU (0x1227)
  → t8006/checkm8-usbliter8-Forschung
  → PWND-Nachweis
  → PongoOS-Loader
  → audioOS-/XNU-Analyse
  → angepasste Kernel-Patches
  → kontrollierter experimenteller Boot
```

Der vollständige Pfad ist **nicht** erreicht. Insbesondere sind PWND und laufendes PongoOS auf dem HomePod mini **UNKNOWN**.

## Getestete Hardware

- HomePod mini
  - ProductType `AudioAccessory5,1`
  - Board `b520ap` / `B520AP`
  - Apple S5 / `t8006`
  - CPID `0x8006`
- Apple-Silicon-Macs als USB-/Recovery-/VDM-Host
- Waveshare RP2350-PiZero
  - RP2350B
  - PIO-USB: D+ auf GP6, D− auf GP7
- USB-C-Breakouts, passive Adapter, Kabel und Hub-Konstellationen
- FUSB302-/Tamarin-C-Architektur als externe PD-/VDM-Plattform (**EXPERIMENTAL**, kein bestätigter vollständiger HomePod-Handoff)

Private Gerätekennungen, Nonces, Seriennummern, Konten und lokale Hostdaten wurden aus dieser Kopie entfernt.

## Forschungsansatz

Die Arbeit wurde in getrennten Strängen geführt:

1. USB- und Gerätezustände beobachten und eindeutig klassifizieren.
2. BootedOS-, Recovery-, RestoreOS- und SecureROM-DFU-Pfade getrennt behandeln.
3. Apple-VDM/DBMa auf der USB-C-CC-Ebene untersuchen.
4. iBSS/iBEC- und Restore-Uploadketten mit offiziellen, personalisierten Komponenten untersuchen.
5. RP2040/RP2350 als USB-Host- und Messplattform aufbauen.
6. Änderungen an externen Projekten ausschließlich als reproduzierbare Patches erhalten.
7. Fehlversuche und widerlegte Hypothesen ebenso dokumentieren wie Erfolge.

## DFU, Recovery und RestoreOS

### CONFIRMED

- BootedOS wurde am USB-PID `0x12B0` beobachtet.
- Recovery wurde am USB-PID `0x1281` beobachtet.
- In dokumentierten Referenzläufen wurde SecureROM-DFU als `05AC:1227` mit SRTG `iBoot-3988.0.0.2.12` beobachtet.
- Ein offiziell personalisiertes iBSS wurde in einem dokumentierten Lauf von SecureROM-DFU akzeptiert; anschließend erschien Recovery `0x1281`.
- Ein personalisiertes iBEC wurde in einem Folgelauf geladen und mit `go` gestartet; die USB-Identität blieb Recovery.
- Restore-Komponenten bis einschließlich Kernel/`bootx` wurden hostseitig akzeptiert.

### FAILED

- `bootx` führte in den dokumentierten manuellen Versuchen nicht zum erwarteten RestoreOS-PID `0x12AC`.
- Recovery-Exit-Befehle mit erfolgreichem Host-Rückgabecode brachten das Gerät nicht zuverlässig zu BootedOS zurück.
- Ein Rückgabecode `0` allein ist kein Beleg für einen dauerhaften Zustandswechsel.

### UNKNOWN

- Die genaue Ursache des ausbleibenden RestoreOS-Starts.
- Ein stabil reproduzierbarer, rein eigener Handoff von `0x1227` zu PWND und PongoOS.

## Apple VDM und DBMa

### CONFIRMED

- Apple-VDM-Kommandos:
  - `0x10` — Get Action List
  - `0x11` — Get Action Info
  - `0x12` — Perform Action
- ACK, NAK und BUSY können getrennt klassifiziert werden.
- `0x0106` (DFU/Hold) wurde akzeptiert, erzeugte aber in den betreffenden Läufen kein klassisches Host-USB-DFU-Gadget.
- `0x0606` (DFU USB) wurde mit Info-Packing akzeptiert; der beobachtete Transport blieb dennoch CC-only.
- `0x4606` (Debug USB) wurde in einem Lauf abgelehnt.
- Ein gewöhnlicher Hub transportierte den benötigten UVDM-Pfad nicht zuverlässig; das Direktkabel funktionierte.

### EXPERIMENTAL

- HomePod-spezifisches Packing in einem Tamarin-C-Patch.
- UART/Pin-Mapping über `0x0306`.
- SPMI-/I²C-/4CC-Untersuchungen über AppleHPM-/AppleUVDM-Schnittstellen.

Ein ACK für eine VDM-Aktion beweist weder SecureROM-DFU noch PWND.

## Pico, RP2350 und USB/PD

### CONFIRMED

- Für das verwendete Waveshare RP2350-PiZero gilt D+=GP6 und D−=GP7.
- Das ältere RP2350-Zero-Profil mit GP12/GP13 und WS2812 passt nicht zur physischen PiZero-Hardware.
- Die PIO-USB-Buchse des Boards ist kein vollständiger USB-C-Host-Port: CC-Rolle, VBUS-Politik und PD müssen separat korrekt gelöst werden.
- Host-Enumeration, EP0-Diagnose und CDC-Logging wurden als eigene Werkzeuge implementiert.

### EXPERIMENTAL

- Timing- und Handshake-Änderungen am externen usbliter8/Pico-PIO-USB-Pfad.
- Tamarin-C/FUSB302 als CC-/VDM-Seite und ein separater RP2350 als D+/D−-Host.
- Eine kombinierte, unterbrechungsfreie Handoff-Architektur.

### FAILED

- Passives Abgreifen von D+/D− bei getrenntem CC-/Power-Peer erzeugte nicht zuverlässig die benötigte USB-Enumeration.
- UVDM-ACK allein aktivierte USB2 nicht.

## Bisher bestätigte Kernergebnisse

1. HomePod mini, S5/t8006 und b520ap sind in BootedOS, Recovery und dokumentierten DFU-Läufen hostseitig identifizierbar.
2. Apple-VDM Action List, Action Info und Perform sind zugänglich und messbar.
3. Soft-DFU-Aktionen und SecureROM-USB sind getrennte Ebenen.
4. Der offizielle iBSS/iBEC-Handoff ist prinzipiell beobachtbar.
5. Ein akzeptiertes `bootx` garantiert keinen erfolgreichen RestoreOS-Start.
6. USB-C-CC/PD und USB2-D+/D− müssen als getrennte, aber gekoppelte Transportebenen behandelt werden.
7. Der t8006-/Pongo-/usbliter8-Codepfad bleibt **EXPERIMENTAL**, solange PWND und laufendes PongoOS nicht bestätigt sind.

## Fehlgeschlagene Ansätze und Sackgassen

- Hub als transparenter Ersatz für den direkten UVDM-Pfad.
- Gleichsetzung von `0x0106` oder `0x0606` mit SecureROM-PID `0x1227`.
- Annahme, dass ein ACK automatisch USB2 aktiviert.
- Rein passive Breakout-/Datenabgriffe ohne konsistente CC-/PD-/VBUS-Rollen.
- RestoreOS-Erwartung allein aufgrund eines erfolgreichen `bootx`-Transfers.
- Browser-/Heimnetzpfade als Ersatz für DFU/BootROM.

Diese Negativergebnisse sind Bestandteil der Veröffentlichung, weil sie Wiederholungsarbeit vermeiden.

## Aktueller Forschungsstand

| Bereich | Status |
|---|---|
| BootedOS-/Recovery-Beobachtung | **CONFIRMED** |
| Referenz-DFU `0x1227` | **CONFIRMED** in dokumentierten Läufen |
| iBSS/iBEC-Handoff | **CONFIRMED** in dokumentierten Läufen |
| RestoreOS nach `bootx` | **FAILED** |
| Apple-VDM/DBMa-Grundprotokoll | **CONFIRMED** |
| RP2350 Host-/Diagnoseplattform | **EXPERIMENTAL** |
| PWND auf HomePod mini | **UNKNOWN** |
| PongoOS auf HomePod mini | **UNKNOWN** |
| gepatchtes audioOS | **UNKNOWN** |

## Repository-Struktur

```text
docs/          eigene Forschungsberichte und historische Dokumentation
src/           eigener Quellcode und eigene Anwendungen
scripts/       eigene Analyse-, Capture- und Steuerwerkzeuge
patches/       ausschließlich eigene Änderungen gegen externe Upstreams
configs/       anonymisierte Beispielkonfigurationen
experiments/   Versuchsbeschreibungen, Erfolgs-/Fehlerberichte, Chronologie
measurements/  anonymisierte USB-/VDM-/DFU-Messwerte und Logs
hardware/      eigene Hardwaredokumentation
firmware/      keine fremden Artefakte; nur Hinweise/Reproduktion
references/    Policy, Provenienz und externe Referenzen
```

## Externe Werkzeuge

Für diese Forschung wurden unter anderem macvdmtool, usbliter8, PongoOS, Tamarin-C, Pico SDK, Pico-PIO-USB, libirecovery, libimobiledevice und pymobiledevice3 verwendet.

Die Originalprojekte sind **nicht Bestandteil** dieses Verzeichnisses. Details, Versionen und Ergebnisse stehen in [`THIRD_PARTY.md`](THIRD_PARTY.md). Unsere Änderungen befinden sich ausschließlich unter [`patches/`](patches/).

## Datenschutz und Veröffentlichung

- `/Users/<USER>` ersetzt lokale Benutzerpfade.
- ECIDs, UDIDs, Seriennummern, Nonces, Konten, E-Mails, IP-/MAC-Adressen und Secrets sind entfernt.
- Generische technische IDs wie VID/PID, CPID, Modell-, Board- und Action-IDs bleiben erhalten.
- Apple-Firmware und personalisierte Restore-Komponenten sind ausgeschlossen.
- Siehe [`REDACTION_REPORT.md`](REDACTION_REPORT.md), [`EXCLUDED_FILES.md`](EXCLUDED_FILES.md) und [`PUBLIC_MANIFEST.md`](PUBLIC_MANIFEST.md).

## Reproduzierbarkeit

Installiere externe Werkzeuge aus ihren Originalquellen und wende bei Bedarf den passenden Patch aus `patches/` gegen den in `THIRD_PARTY.md` genannten Basis-Commit an. Firmware- oder Restore-Komponenten müssen rechtmäßig aus eigenen Quellen bezogen werden und werden hier nicht verteilt.

- Durchgehende Versuchskette: [`docs/REPRODUCTION_CHAIN.md`](docs/REPRODUCTION_CHAIN.md)
- Tool-/Patch-/Build-Anleitung: [`docs/TOOL_BUILD_AND_PATCH_GUIDE.md`](docs/TOOL_BUILD_AND_PATCH_GUIDE.md)
- Firmware-Komponentenkatalog: [`firmware/COMPONENT_IDENTIFICATION.md`](firmware/COMPONENT_IDENTIFICATION.md)
- Noch fehlende Reproduktionsdaten: [`MISSING_FOR_REPRODUCTION.md`](MISSING_FOR_REPRODUCTION.md)
