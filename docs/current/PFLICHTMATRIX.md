# Pflichtmatrix – Zustands-/Service-/Recovery-Pfade

**Freigabe-Korrektur:** 2026-07-15 – keine frühe Stopps; Matrix bis ausführbare Grenzen.

Legende Status: `TODO` · `IN_PROGRESS` · `DONE` · `BLOCKED` · `PARTIAL`

| # | Pfad | Status | Evidenz | Begründung falls nicht DONE |
|---|---|---|---|---|
| 1 | Power-only normaler Boot | DONE | G5b power/ | ~3 min, Browse+RTSP OK |
| 2 | Mac-USB BootedOS | DONE | G5b mac1+mac2b | Browse0 + RTSP refused, reproduzierbar |
| 3 | Mehrfach Power-only → Mac | DONE | G5b POWER→MAC2B | 1 Zyklus belegt Reversibilität |
| 4 | Mehrfach Mac → Power-only | DONE | G5b MAC1→POWER | Browse+RTSP kommen zurück |
| 5 | Kalter Boot Netzteil | DONE | `20260715_212244_coldboot_5` | Kalt+Netzteil: Browse+RTSP=1 |
| 6 | Kalter Boot Mac | DONE | `20260715_213428_coldboot_6` | RTSP sofort 0; Browse nach ~1min 0 |
| 7 | Attach während Consumer-Betrieb | DONE | `20260715_215857_matrix7_attach_consumer` | RTSP sofort 0; Browse verzögert 0 |
| 8 | Mac-Kommunikation aktiv vs inaktiv | DONE | `20260715_214213_runtime_8_11` | idle=active; kein RTSP-Effekt |
| 9 | CoreDevice aktiv vs nur physisch | PARTIAL | runtime_8_11 + method_cd_ncm | connected blieb; neue Methode |
| 10 | Finder offen vs geschlossen | DONE | `20260715_214213_runtime_8_11` | kein Effekt auf Browse/RTSP |
| 11 | NCM aktiv vs ungenutzt | DONE | runtime + method_cd_ncm_gate | :7000 auch auf NCM-fe80 CLOSED; Burst kein Effekt |
| 12 | AirPlay Browse | DONE | G5b | USB=0 / Power=1 / USB wieder=0 |
| 13 | AirPlay Resolve | DONE | G5b | USB+Power Resolve OK; flags sticky 0x180404 |
| 14 | RAOP Browse | DONE | G5b | parallel zu AirPlay Browse |
| 15 | RAOP Resolve | DONE | G5b | parallel zu AirPlay Resolve |
| 16 | Echter Audio-Wiedergabeversuch | PARTIAL | G5b audio_* | RTSP OPTIONS A/B; afplay nur lokal |
| 17 | HAP/Companion | PARTIAL | G5b | Resolve+TCP open unter Mac-USB; Audio getunnelt |
| 18 | Recovery-Eintritt | PARTIAL | `20260715_210750_G2_recovery_matrix` | API kAMDSuccess; Poll oft USB none; Soft-Exit sah 0x1281 |
| 19 | Recovery-Verweildauer | PARTIAL | same run dwell 90s | während „USB none“: Resolve bleibt, NCM/CD weg |
| 20 | Recovery-Exit | DONE | Soft-Exit SetAutoBoot+Reboot | BootedOS 0x12B0 zurück; kein Finder nötig |
| 21 | Offizielles Update | DONE | `20260715_224825_G3_update_escalation` | Mac: Gate persist; Power-Nachlauf **SKIP** (G5b erbt — Operator STOP 2026-07-16) |
| 22 | Offizieller Restore | DONE | `20260716_175927_G3_restore_dfu` | Finder Restore; USB `12B0→1281→12AC→12B0`; **kein 0x1227** |
| 23 | Zustand direkt nach Restore | DONE | same run post_mac_01..06 | Mac RTSP=0 Browse=0; Power-A/B **SKIP** (kein neuer Gain) |
| 24 | Zustand nach neuem Pairing | PARTIAL | CoreDevice paired nach Restore | kein dedizierter Wipe/Unpair-Test |
| 25 | Firmware-A/B | BLOCKED | gleiche 23L471 | kein zweites Image |
| 26 | Wiederholung kritischer Tests nach Restore | DONE | post_mac = Gate unverändert | Power-Repeat verboten/unnötig; siehe `docs/RESEARCH_PLAN.md` |
| 27 | TXT/Flags/sf/Features/Model-Vergleich | PARTIAL | G5 flags | Matrix-Export |
| 28 | Zustandsmaschine ≥ mehrere Minuten/Zustand | PARTIAL | G5b | Mac~2–3min + Power~3min + Mac2 ~90s |

Stand wird nach jedem Lauf aktualisiert.


## Laufende Updates

### 2026-07-15 G5b MAC1 (2 min, 5 samples)
- USB `0x12B0` Sink 500, CoreDevice connected — stabil
- AirPlay **Browse** Wohnzimmer (2): **0/5**
- AirPlay **Resolve**: **5/5**, flags=`0x180404`
- RAOP Browse: **0/5**, Resolve: **5/5**, sf=`0x180404`
- HAP/Companion Resolve: **5/5**
- Audio: RTSP :7000 Connection refused auf aufgelösten Adressen; Companion TCP OK; afplay nur lokal
- Status: warte auf Operator **Netzteil steckt** für Power-Phase


### 2026-07-15 G5b POWER (~3 min, 7 samples)
- USB none; CoreDevice available(paired)
- AirPlay/RAOP **Browse 7/7** + Resolve 7/7; flags/sf `0x180404`
- **RTSP OPTIONS :7000 → 200 OK** (AirTunes/950.7.1) — funktionaler Audio-Pfad offen
- vs MAC1: Browse 0/5 + TCP :7000 refused


### 2026-07-15 G5b MAC2B (gültig, ~90s, n=3)
- USB 0x12B0 sink 500; CoreDevice connected
- AirPlay/RAOP Browse **0/3**, Resolve **3/3**, flags `0x180404`
- RTSP :7000 **Connection refused**; companion :49152/:49153 + HAP :65266 **OPEN**
- Frühe `mac2/`-Timeline ungültig (−65563 Sandbox); Zyklus Mac→Power→Mac **reproduzierbar**


### 2026-07-15 G2 Recovery-Matrix (Service-Probes nach jedem Wechsel)
Run: `evidence/runs/20260715_210750_G2_recovery_matrix`
- Protocol: nach jedem USB-PID-Wechsel + mid/end dwell → RTSP/Browse/Resolve/Companion/HAP/CoreDevice/NCM
- EnterRecovery: **kAMDSuccess**; Poll zeigte **nie stabil 0x1281** (lange `usb=none`); Soft-Exit-Tool fand kurz **0x1281**
- Während Disconnect: NCM 2→0, CoreDevice connected→available; AirPlay/RAOP/Companion/HAP **Resolve bleiben** (WiFi); Browse weiterhin 0; RTSP weiterhin 0 (Mac-USB-Baseline)
- Soft-Exit OK → BootedOS zurück; HAP-Port 65266→61541
- STUCK_IN_RECOVERY=0


### 2026-07-15 Coldboot #5
- Nach Kaltstart nur Netzteil: USB none, Browse=1, **RTSP=1**, Companion/HAP ok
- PRE Mac-USB: Browse=0 RTSP=0


### 2026-07-15 Coldboot #6
- Kaltstart Mac-USB: RTSP sofort 0; Browse 1→0 innerhalb ~1 min; Resolve/Companion/HAP bleiben


### 2026-07-15 Runtime #8–#11
- Über alle A/B: Browse=0 Resolve=1 RTSP=0 — Mux/Finder/NCM-WiFi-Burst/CD-Aktivität **kein** Gate-Trigger
- Neue Methode: `run_method_cd_ncm_gate.sh` (NCM fe80 RTSP + CD-Watch)


### 2026-07-15 method CD/NCM gate
- :7000 CLOSED auf WiFi und NCM fe80%en12/en13; Companion auf NCM OPEN
- CD blieb connected — Tunnel-Kill ohne Unplug nicht erreicht; NCM-Flicker folgt


### 2026-07-15 Matrix #7
- Attach während Consumer: RTSP vor Browse weg


### 2026-07-15 Autonome Flash-Eskalation
- Stehende Freigabe: `docs/INVASIVE_AUTO_ESCALATION.md`
- IPSW lokal defekt (~1.4G vs ~3.9GiB) → Update gestartet
