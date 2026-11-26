# Recovery kontrolliert — Verdict (2026-11-26)

**Artefakt:** `recovery_controlled_20261126_153911.json`  
**Freigabe:** Nutzer — volle Berechtigung (Enter + Exit).

## Epistemik (übernommen)

| These | Alter Status | Jetzt |
|-------|----------------|-------|
| AFC/Downloads-Consumer via SoundBoard-Strings | teils als „widerlegt“ | **offen** |
| TEMPORARY-FSEvents ohne fremdes Event in 4 s | teils als „widerlegt“ | **offen** |

Code: `exec_hypothesis_prereq_probe.py` (`verdict_hint` / `state_after`).

## Durchführung

| Phase | Ergebnis |
|-------|----------|
| Baseline (Booted) | RSD **80** Dienste; `getpreflightinfo` **ok**; `irecovery -q` **FAIL** (erwartet) |
| `enter_recovery` | **ok** |
| Recovery (lesend) | `irecovery -q`/`-m`: **MODE: Recovery**, CPID `0x8006`, Product `AudioAccessory5,1` |
| RSD/tunneld in Recovery | **0** HomePod-Tunnel — **gesamte CoreDevice-Matrix weg** |
| `irecovery -n` Exit | **rc 0** |
| Post-Exit ≤120 s | **tunnel_ok: true**; `irecovery -q` wieder FAIL |

**Rückweg:** live bestätigt (`RECOVERY_RETURN_PATH_VERIFIED.md` aktualisieren: Primärpfad `-n` funktioniert).

## Zusätzliche Fähigkeiten nur in Recovery (vs. Booted)

| Fähigkeit | Booted | Recovery |
|-----------|--------|----------|
| RSD (~80 Host-Dienste) | ja | **nein** |
| `restoreserviced` / `getpreflightinfo` über Tunnel | ja | **nein** (kein Tunnel) |
| CoreDevice App/File/Debug/Install-Shims | ja | **nein** |
| **iBoot** (`irecovery`) Geräteinventory | nein | **ja** (MODE, NONC/SNON, BoardIDs) |
| USB Recovery-PID `0x1281` | nein | *JSON-USB-Parser leer; irecovery reicht als Nachweis* |

Recovery **entzieht** die bisherigen FIRST-CODE-Hebel (AppService, FileService, spawn) und **ersetzt** sie durch den klassischen **Restore/iBoot-Kanal** — nicht durch eine parallele Developer-Oberfläche.

## Neuer Exec-Mechanismus für FIRST CODE?

**Nein** — in diesem Lauf **nicht** technisch begründet:

1. Es wurde **kein** Ramdisk, iBEC, Shell-Befehl oder Restore-Payload gesendet (absichtlich).
2. iBoot-Zugriff ist **bekanntes** Apple-Restore-Primitive; ohne signierte Boot-Kette kein Pfad zu **eigenem** Mach-O.
3. Hypothese „Recovery-RAMdisk mit schwächerer Policy“ bleibt **ungeprüft live** (dafür wäre Ramdisk-Mount/Restore nötig — nicht Teil dieses Read-only-Laufs).

## Recovery als Kandidat

**Weiter begründet**, aber Richtung **Welt B / Restore-Stack**, nicht Erweiterung von CoreDevice-Exec:

- Stärker: bestätigter Moduswechsel + iBoot-Read + dokumentierter Exit.
- Schwächer für Luna ohne Install: Booted-Hebel fallen in Recovery weg.

## Nächste sinnvolle Hebel (nur mit neuer Freigabe/Hypothese)

- Lesende iBoot-Umgebung (`irecovery` env/syslog) **ohne** Upload.
- Recovery-Ramdisk-Inhalt offline (IPSW) vs. live Mount-Politik — **separates** Protokoll.
- `getappparameters` erneut testen **falls** gestufter Ramdisk-Boot ohne Full-Restore (hohes Risiko — nicht Default).

## FIRST CODE EXECUTION

**NEIN** (unverändert).