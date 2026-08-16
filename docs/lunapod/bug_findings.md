# Bug Findings — Phase 2 (reproduzierbare Auffälligkeiten)

**Erzeugt:** 20260710_155722 (UTC)
**Kriterium:** nur abweichendes, reproduzierbares Verhalten — keine normalen RC-0-Leerlauf-Sockets

---

## BF-001 — `com.apple.mobile.file_relay`

| Feld | Wert |
|------|------|
| Symptom | ECONNRESET nach gültigem Sources-Request |
| Detail | Sources=SystemConfiguration / CrashReporter → Socket errno 54 |
| Reproduktion | 3/3 Sources-Läufe |
| Log | `docs/file_relay_abgeschlossen.md, tools/file_relay_source_test.c` |
| Zeitstempel | 2026-07-10 |

## BF-002 — `com.apple.mobile.file_relay`

| Feld | Wert |
|------|------|
| Symptom | EOF sofort nach Sources=Network |
| Detail | 0 Bytes Archiv; kein Plist |
| Reproduktion | 1/1 |
| Log | `docs/file_relay_abgeschlossen.md` |
| Zeitstempel | 2026-07-10 |

## BF-003 — `com.apple.mobile.file_relay`

| Feld | Wert |
|------|------|
| Symptom | ReceiveMessage 0xE8000084 |
| Detail | Nach SendMessage RC 0, keine gerahmte Antwort |
| Reproduktion | 3/3 Sources |
| Log | `docs/file_relay_abgeschlossen.md` |
| Zeitstempel | 2026-07-10 |

## BF-004 — `RSD-Suffixed Services (7 Dienste)`

| Feld | Wert |
|------|------|
| Symptom | SecureStart 0xe8000003 |
| Detail | logTransfer, logRelay, lockdown.remote.untrusted, tunnelservice, shim.remote, ldwatch, restored |
| Reproduktion | logs/raw/20260710_161555_secure_start_service_sweep.stdout.txt — je 1 Lauf |
| Log | `logs/raw/20260710_161555_secure_start_service_sweep.stdout.txt` |
| Zeitstempel | 2026-07-10 16:15:55 |

## BF-005 — `Mux-Dienste (6× SecureStart RC 0)`

| Feld | Wert |
|------|------|
| Symptom | EOF_immediate bei idle recv nach SecureStart |
| Detail | insecure_notification_proxy, notification_proxy, file_relay, heartbeat, house_arrest, mobile_image_mounter — Peer=Local ULA fdba:e42:594e::2 |
| Reproduktion | 6/6 — logs/phase2/20260710_155722/protocol_fingerprint.stdout.txt |
| Log | `logs/phase2/20260710_155722/protocol_fingerprint.stdout.txt` |
| Zeitstempel | 20260710_155722 |

## BF-007 — `com.apple.osanalytics.logTransfer / logRelay`

| Feld | Wert |
|------|------|
| Symptom | TCP ECONNREFUSED auf dump-local-ports |
| Detail | Ports aus JSON (z. B. 59986/59987) — kein Lauscher zum Messzeitpunkt |
| Reproduktion | 1/1 — logs/phase2/20260710_155722/rsd_port_probe.txt |
| Log | `logs/phase2/20260710_155722/rsd_port_probe.txt` |
| Zeitstempel | 20260710_155722 |

## BF-006 — `com.apple.mobile.file_relay`

| Feld | Wert |
|------|------|
| Symptom | EOF_immediate bei idle recv nach SecureStart |
| Detail | Neuer Fingerprint-Lauf |
| Reproduktion | 1/1 — 20260710_155722 |
| Log | `/Users/<USER>/Desktop/LunaPod_Export/logs/phase2/20260710_155722/protocol_fingerprint.stdout.txt` |
| Zeitstempel | 20260710_155722 |

---

## Positiv beobachtet (Mux-Probes 20260710_160844)

| Dienst | Ergebnis |
|--------|----------|
| `insecure_notification_proxy` | ObserveNotification Send RC 0, 10 s Lauschen 0 Bytes (kein Event) |
| `mobile_image_mounter` | QueryDeveloperModeStatus, LookupImage (3 Types), QueryNonce, QueryPersonalizationIdentifiers | QueryCryptexNonce (EOF); Manifest braucht ImageSignature |

Log: `logs/phase2/mux_probes_20260710_160844/`

---

## Nicht beobachtet (Phase 2 bisher)

- Kernel Panic
- reproduzierbarer Dienstabsturz (Host oder Gerät)
- Speicherfehler / Parser-Crash auf Host
- inkonsistente Antworten bei identischem Request (file_relay: konsistent negativ)

## Nächste Bug-Hunt-Schritte (Hypothesen — nicht belegt)

- Minimal-Handshake pro Mux-Dienst (OSS-documented first message only) — könnte Abweichungen zeigen
- `remotectl echo` / signiertes netcat auf RSD-Ports — Transport alternativ zu SecureStart

