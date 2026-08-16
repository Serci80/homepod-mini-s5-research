# GitHub Publish Checklist

Vor einem öffentlichen Push prüfen:

- [x] Persönliche IDs entfernt (UDID, ECID, CoreDevice-UUID, IPs, MAC, Hostnamen) — Audit 2026-07-12
- [x] `config/homepod_local.json` **nicht** im Repo (nur `.example.json`; gitignored)
- [x] `PRIVATE_NOTES.md` **nicht** im Repo (gitignored)
- [x] Keine Apple-Framework-Binaries / `.dylib` aus dem System
- [x] Keine Pairing-Zertifikate / Keys
- [x] Keine privaten Logs (`evidence/private/`, `*.pcap`)
- [x] Keine IPSW-Dateien / großen Binärdumps
- [x] Quellcode in `source/` vorhanden
- [x] Ergebnisse reproduzierbar beschrieben (`docs/` + audit matrices)
- [x] Bekannte Fehlschläge dokumentiert (Exit Recovery, Sleep/Wake) — `NEGATIVE_RESULTS.md`
- [x] Recovery-Risiko erklärt (Enter ohne sicheren Exit) — `CONTROL_PANEL.md` / README
- [x] Screenshots: Verzeichnis **gitignored** (nur lokal; öffentliche Bestätigung in `docs/RECOVERY_CONFIRMED.md`)
- [x] `LICENSE` (MIT)
- [x] `evidence/INDEX.md` mit SHA-256
- [x] README Research Summary + getrennte API/send/USB-Finder-Stufen

Re-check privacy with:

```bash
rg -n '192\.168|/Users/|00008006-|BE5777EF|H0KFT' --glob '!config/homepod_local.json' --glob '!PRIVATE_NOTES.md' --glob '!screenshots/**'
```
