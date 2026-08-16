# Ausgeschlossene Dateien und Bäume

Die Vollständigkeitsprüfung behält technische Rohlogs, Captures, Fehler, Timings und Analyseausgaben. Ausgeschlossen bleiben nur Materialklassen, die nicht eigenständig veröffentlicht werden dürfen oder nicht sicher anonymisiert werden können.

## Weiterhin ausgeschlossen

- Apple-Firmware-Binaries und Extraktionsbäume: IPSW, IMG4/IM4P/IM4M, KernelCache, RestoreRamDisk, SEP, DeviceTree, TrustCache und Baseband-Firmware
- gerätegebundene TSS-Tickets, SHSH-Dateien und personalisierte Restore-Komponenten
- vollständige fremde Source-Trees: macvdmtool, usbliter8, PongoOS, Tamarin-C, Pico SDK und Pico-PIO-USB
- virtuelle Umgebungen, Site-Packages, Toolchains, Build-Verzeichnisse und fremde Binärartefakte
- private lokale Konfigurationen und Notizen (`PRIVATE_NOTES.md`, `homepod_local.json`)
- unreviewte `incoming/`-Inhalte
- Originalscreenshots mit nicht sicher pixelredigierten persönlichen Werten
- fremde App-/DDI-Testarchive und ZIP-Fixtures
- historisch geprüfte usbliter8-Upstream-Trees unter Artefakten; ersetzt durch Hash-Inventare
  (`SOURCE_TREE_INVENTORY.json` / `EXTRACT_INVENTORY.json`), eigene Berichte und `patches/usbliter8-homepod-changes.patch`

## Bewusst wiederaufgenommen

Nach der neuen Reproduktionsregel wurden die früher nur wegen ihrer Größe oder ihres hostweiten Umfangs ausgeschlossenen Textdaten anonymisiert wiederaufgenommen:

- `measurements/dfu_logs/*/pre_ioreg.txt`
- `measurements/legacy_traces/**/unified_log_raw.txt`
- `measurements/legacy_traces/**/unified_log_filtered.txt`
- LunaPod-Raw-/Recovery-/Hardware-Logs unter `measurements/lunapod_*_full/`
- vollständige textuelle Attempt-Artefakte unter `experiments/artifacts/`
- textuelle Evidence unter `experiments/evidence_full/`
- Apple-VDM-/UVDM-Strings-, Symbol-, ioreg- und Disassembly-Ausgaben als eigene Analyseartefakte

Diese Dateien wurden nicht gekürzt. Private Pfade, Namen, Netzwerkwerte, Gerätekennungen, Nonces, UUIDs und Secrets sind durch Platzhalter ersetzt. Code-Adressen, Register, Offsets, VID/PID, CPID, Board-/Chipwerte, VDM-Wörter, Firmware-/Buildwerte, Hashes, Timings und Fehler bleiben erhalten.

## Originale

Originaldateien außerhalb von `HOMEPOD_PUBLIC_RESEARCH` wurden weder geändert noch verschoben. Die Public Copy enthält keine Symlinks auf ausgeschlossene Originale.
