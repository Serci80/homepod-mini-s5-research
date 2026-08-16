# Firmware-Hinweis

Diese Public Copy enthält keine Apple-Firmware und keine Binärartefakte fremder Projekte.

Auch lokale UF2-/BIN-/ELF-Ausgaben aus usbliter8, PongoOS oder Tamarin-C wurden nicht übernommen, weil sie gegen externe Quellbäume und SDKs gebaut wurden. Unsere Änderungen stehen als Patches unter `../patches/`; eigene Pico-Quellen stehen unter `../src/`.

Reproduktionsprinzip:

1. Externes Projekt aus der in `../THIRD_PARTY.md` genannten Originalquelle beziehen.
2. Genannten Basis-Commit auschecken.
3. Eigenen Patch aus `../patches/` anwenden.
4. Abhängigkeiten aus ihren Originalquellen installieren.
5. Lokal bauen.

Apple-IPSWs, IMG4/IM4P, RestoreRamDisks, KernelCaches, TSS-Tickets und personalisierte Komponenten müssen rechtmäßig selbst bezogen bzw. erzeugt werden und werden hier nicht verteilt.
