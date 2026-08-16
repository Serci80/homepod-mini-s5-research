# Provenienz der technischen Wiederaufnahme

Stand: 2026-08-16

Die Vollständigkeitsprüfung verglich die Public Copy read-only mit den ursprünglichen Forschungsdaten. Änderungen erfolgten ausschließlich in `HOMEPOD_PUBLIC_RESEARCH`.

## Wiederaufgenommene Quellenklassen

- HomePod-Recovery-Artefakte: `4780` Text-/Metadatendateien
- vollständige technische Evidence: `4471` Dateien
- LunaPod-Exports: `356` Dateien
- LunaPod-Raw-/Hardware-Logs: `2261` Dateien
- Legacy-Traces einschließlich Unified Logs: `215` Dateien
- DFU-Läufe: `79` Dateien

## Transformationsregel

Erhalten wurden vollständige technische Zeilen, Reihenfolgen, Zeitstempel, Fehler, Adressen, Register, Offsets, USB-IDs, CPID/BDID, Board-/Chipwerte, Firmware-/Buildwerte, Manifest-Feldnamen, VDM-Wörter, Hashes und Timings.

Ersetzt wurden ausschließlich lokale Benutzerpfade, persönliche Namen/Konten, E-Mail, private IP-/MAC-Werte, Host-/Geräte-UUIDs, ECID/UDID/Seriennummern, AP-/SEP-Nonces, Sessions/Cookies, Tokens, Passwörter und Private Keys.

## Nicht kopiert

Apple-Binaries, personalisierte IMG4/Tickets, fremde Source-Trees, SDKs, virtuelle Umgebungen, Buildprodukte, unredigierte Screenshots und private Konfigurationen. Details stehen in `EXCLUDED_FILES.md` und `MISSING_FOR_REPRODUCTION.md`.
