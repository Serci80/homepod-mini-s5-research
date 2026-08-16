# T8006_IBEC_HANDOFF_001

**Ziel:** Offizieller Übergang laufendes **iBSS** → personalisiertes **iBEC** (nur iBEC + einmal `go`).  
**Gerät:** AudioAccessory5,1 / b520ap / CPID `0x8006` / ECID `<REDACTED_DEVICE_ID>`  
**Lauf:** 2026-08-07 ≈15:42 UTC  
**Artefakte:** `artifacts/t8006_ibec_handoff_001/`

Labels: **FAKT** | **STARKE INFERENZ** | **UNBEKANNT**

---

## Ergebnis

**SUCCESS.** iBSS-Recovery (`0x1281`, kein `SRTG`) lud personalisiertes **iBEC.b520** (IPSW **26.6 / 23L773 Erase**) über Recovery-Bulk, dann einmal **`go` (b_request=1)**. Bus: `0x1281` → **leer ≈2,09 s** → wieder **`0x1281`**. Keine weitere Komponente gesendet.

**Laufender Code nach Evidenz:** **iBEC** — STARKE INFERENZ (offizieller Upload+`go` + Reenum ohne `SRTG`; USB-Identität weiter Recovery). Rein USB-seriell ist iBSS vs. iBEC kaum unterscheidbar — der Übergang ist der kausale Beleg.

---

## 0. Preflight — FAKT

| Feld | Wert |
|------|------|
| PID | `05AC:1281` |
| MODE | Recovery |
| Stage-Markierung | **iBSS** (Vorgänger: iBSS-only-Handoff; `SRTG` abwesend) |
| Product | `Apple Mobile Device (Recovery Mode)` |
| Serial | `SDOM:01 CPID:8006 … IBFL:3C SRNM:[<REDACTED_DEVICE_ID>]` |
| NONC | `<REDACTED_NONCE><NONCE_SUFFIX_REDACTED>` |
| SNON | `<REDACTED_NONCE><NONCE_SUFFIX_REDACTED>` |
| SRTG | N/A / absent |

Quellen: `pre_irecovery_q.txt`, `pre_usb.json`, `preflight.json`.

---

## 1. BuildIdentity — FAKT

| Feld | Wert |
|------|------|
| IPSW | `AudioAccessory5,1_26.6_23L773_Restore.ipsw` |
| RestoreBehavior | **Erase** |
| Variant | Customer Erase Install (IPSW) |
| iBEC Path | `Firmware/dfu/iBEC.b520.RELEASE.im4p` |
| Personalize | True |
| BuildString | `iBoot-13822.120.5~2081` |

---

## 2. TSS — FAKT

| Frage | Antwort |
|-------|---------|
| Neues Ticket geholt? | **Ja** |
| Grund | iBEC-Digest braucht `ApImg4Ticket`; NONC war unverändert, Ticket dennoch frisch für diese Komponente/Build |
| Nonce verwendet | dieselbe AP/SEP-NONC wie Preflight |
| Ticket-Größe | 6511 B |

`tss_meta.json` / `ApImg4Ticket.der`

---

## 3. Personalize + Upload — FAKT

| Metrik | Wert |
|--------|------|
| iBEC IMG4-Größe | **1 120 895** B |
| Init | Control **`0x41/0`** |
| Chunk-Größe | **`0x8000` (32768)** |
| Pakete | **35** |
| Upload-Start | `2026-08-07T15:42:33.700790Z` |
| Upload-Ende | `2026-08-07T15:42:33.732589Z` |
| Upload-Dauer | **≈0,032 s** |

---

## 4. `go` — FAKT

| Feld | Wert |
|------|------|
| Zeitpunkt | `2026-08-07T15:42:33.732876Z` (sofort nach Upload-Ende) |
| Befehl | `go` mit **`b_request=1`** (einmal) |
| Extra `0x21/1` | **nicht** (build_major 23 ≥ 20) |

---

## 5. Reenumeration — FAKT

USB-Watch:

| t_mono | UTC | PIDs |
|--------|-----|------|
| 0,00 | 15:42:33.692Z | `0x1281` |
| 0,49 | 15:42:34.181Z | **(leer)** |
| 2,55 | 15:42:36.245Z | **`0x1281`** |

| Metrik | Wert |
|--------|------|
| PID vor | `0x1281` |
| PID nach | `0x1281` |
| Bus-Lücke | **≈2,09 s** |
| Reenum-Dauer (leer→zurück) | ≈2,06 s in Watch |

---

## 6. Postflight — FAKT

`irecovery -q` / `postflight.json`:

| Feld | Vorher (iBSS) | Nachher |
|------|---------------|---------|
| MODE | Recovery | Recovery |
| PID | `0x1281` | `0x1281` |
| SRTG | N/A | N/A |
| SRNM | <REDACTED_DEVICE_ID> | <SERIAL_REDACTED> |
| Serial | <REDACTED_DEVICE_ID> | identisch |
| NONC | <NONCE_SUFFIX_REDACTED> | **unverändert** |
| SNON | <NONCE_SUFFIX_REDACTED> | **unverändert** |
| Product | Recovery Mode | Recovery Mode |

---

## 7. Stop-Policy — FAKT

| | |
|--|--|
| Nur iBEC + ein `go` | ja |
| Logo / DeviceTree / Kernel / Ramdisk | **nicht** gesendet |
| Gerät wartet in Recovery auf nächste Restore-Stufe | STARKE INFERENZ |

---

## 8. Offene Punkte

1. USB-Serial unterscheidet iBSS vs. iBEC nicht — Staging nur über Ablauf + Disconnect nach `go`.  
2. Ob iBEC-Build-String per `getenv` lesbar wäre — in diesem Auftrag nicht abgefragt.  
3. Ob NONC bei Ramdisk/Restore später wechselt — UNBEKANNT.

---

## Artefakte

`pre_*`, `preflight.json`, `build_identity.json`, `tss_meta.json`, `ApImg4Ticket.der`, `iBEC.b520.personalized.img4`, `send_stats.json`, `usb_watch.json`, `timeline.json`, `postflight.json`, `post_irecovery_q.txt`, `report_summary.json`, `console.log`  
Tool: `tools/t8006_ibec_handoff_001.py`
