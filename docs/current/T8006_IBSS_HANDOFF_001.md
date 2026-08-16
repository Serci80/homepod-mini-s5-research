# T8006_IBSS_HANDOFF_001

**Ziel:** Offizieller Übergang SecureROM-DFU → personalisiertes iBSS (nur iBSS, keine weitere Stufe).  
**Gerät:** AudioAccessory5,1 / b520ap / CPID `0x8006` / ECID `<REDACTED_DEVICE_ID>`  
**Lauf:** 2026-08-07 ≈15:24 UTC  
**Artefakte:** `artifacts/t8006_ibss_handoff_001/`

Labels: **FAKT** | **STARKE INFERENZ** | **UNBEKANNT**

---

## Ergebnis

**SUCCESS.** SecureROM-DFU (`05AC:1227`) akzeptierte das offizielle, TSS-personalisierte `iBSS.b520` aus IPSW **26.6 / 23L773** (Erase-Identity). Danach Reenumeration als **`05AC:1281` Recovery**; `irecovery` `MODE: Recovery`, `SRTG: N/A`. **Kein iBEC** gesendet.

---

## 0. Preflight — FAKT

| Feld | Wert |
|------|------|
| PID | `05AC:1227` |
| MODE | DFU |
| SRTG | `iBoot-3988.0.0.2.12` (SecureROM) |
| NONC | `<REDACTED_NONCE>` |
| SNON | `<REDACTED_NONCE>` |
| PRODUCT/MODEL | AudioAccessory5,1 / b520ap |

Quelle: `preflight.json` (+ Operator Soft-DFU zuvor).

---

## 1. BuildIdentity — FAKT

| Feld | Wert |
|------|------|
| IPSW | `AudioAccessory5,1_26.6_23L773_Restore.ipsw` |
| RestoreBehavior | **Erase** (`Customer Erase Install (IPSW)`) |
| DeviceClass | b520ap |
| iBSS Path | `Firmware/dfu/iBSS.b520.RELEASE.im4p` |
| Personalize | True |
| BuildString | `iBoot-13822.120.5~2081` |

**Hinweis:** TSS für **26.5 Update** → Server: *„This device isn't eligible for the requested build.“*  
**26.6 Erase** → Ticket OK. **FAKT**

---

## 2. TSS / Personalize — FAKT

| Feld | Wert |
|------|------|
| ApImg4Ticket | 6511 Bytes (`ApImg4Ticket.der`) |
| TSS-Dauer | ≈0,97 s |
| Personalisiertes IMG4 | `iBSS.b520.personalized.img4` **1 120 886** Bytes |
| Header | ASN.1/`IMG4` (enthält IM4P) |

---

## 3. DFU-Transfer — FAKT

| Metrik | Wert |
|--------|------|
| Packet size | **0x800 (2048)** |
| Chunks / Pakete | **548** |
| Erster DNLOAD | `2026-08-07T15:24:07.712698Z` |
| Finish/ZLP (`wValue=548`) | `2026-08-07T15:24:08.429289Z` |
| Upload-Dauer (first→finish) | **≈0,717 s** |
| USB reset (offizieller Finish) | `2026-08-07T15:24:08.429672Z` |

### GETSTATUS-Samples (Roh)

| Paket | raw_hex | bStatus | bState | bwPollTimeout |
|-------|---------|---------|--------|---------------|
| 0 | `003200000500` | OK (0) | **dfuDNLOAD-IDLE (5)** | 50 ms |
| 274 | `003200000500` | OK | 5 | 50 |
| 547 (last) | `003200000500` | OK | 5 | 50 |

Vor Upload: GETSTATE → dfuIDLE (2) — wie Surface/GETSTATE-001. **FAKT**

Letztes Datenpaket: Index 547, Payload-Rest + CRC-Trailer, `post_bState=5`. **FAKT**

---

## 4. Reenumeration — FAKT

USB-Watch (50 ms Poll, Start ≈ Send-Beginn):

| t_mono (s) | UTC | Apple PIDs |
|------------|-----|------------|
| 0,00 | 15:24:07.696Z | `0x1227` |
| 3,27 | 15:24:10.967Z | **`0x1281`** |

| Beobachtung | Label |
|-------------|-------|
| Erste PID nach Handoff | **`0x1281`** |
| Leeres Bus-Fenster (kein Apple-Gerät) | **nicht** in 50 ms-Samples gesehen |
| Dauer 1227→1281 (Watch) | ≈3,27 s ab Watch-Start; ≈2,54 s nach USB-Reset |

**STARKE INFERENZ:** Disconnect kürzer als Poll-Intervall oder Reset→Reenum ohne sichtbare Lücke.

---

## 5. Postflight `irecovery -q` — FAKT

(nach Script-Hang bei unbegrenztem IRecv-Reconnect; Salvage-Query)

```
MODE: Recovery
PID:  0x1281
SRTG: N/A
SRNM: <REDACTED_DEVICE_ID>
NONC: <REDACTED_NONCE>
SNON: <REDACTED_NONCE>
CPID: 0x8006  BDID: 0x22  PRODUCT: AudioAccessory5,1  MODEL: b520ap
```

| Vergleich | Ergebnis | Label |
|-----------|----------|-------|
| NONC vorher/nachher | **unverändert** | FAKT |
| SNON vorher/nachher | **unverändert** | FAKT |
| SRTG | SecureROM-Tag **weg** (`N/A`) | FAKT — nicht mehr ROM |
| MODE | DFU → **Recovery** | FAKT |

**STARKE INFERENZ:** Laufendes Image ist **iBSS** (oder iBSS-kontrollierter Recovery-USB), nicht SecureROM — kein `SRTG`-ROM-Tag, PID Recovery.

---

## 6. Stop-Policy

| Aktion | Status |
|--------|--------|
| Nur iBSS gesendet | **FAKT** |
| iBEC / Ramdisk / Restore | **nicht** gesendet |
| Script hing danach in `IRecv()` ohne Timeout | Tool-Bug; Gerät blieb erreichbar als `0x1281` |

---

## 7. Offene Punkte

1. Warum Reenum direkt `0x1281` statt temporär weiter `0x1227` unter iBSS — plattformspezifisch **UNBEKANNT**/STARKE INFERENZ iBSS-USB-Policy.  
2. Ob NONC bei nächstem iBEC-Schritt wechselt — nicht getestet.  
3. Feinkörnige Disconnect-Dauer (&lt;50 ms) — UNBEKANNT ohne dichteren Capture.

---

## 8. Artefaktindex

| Datei | Inhalt |
|-------|--------|
| `preflight.json` | DFU vor Transfer |
| `build_identity.json` | 26.6 Erase Identity |
| `tss_meta.json` / `ApImg4Ticket.der` | Ticket |
| `iBSS.b520.personalized.img4` | Wire-Payload |
| `send_stats.json` | Chunks, GETSTATUS-Samples, Zeiten |
| `usb_watch.json` | PID-Übergang |
| `irecovery_q_after_salvage.txt` | Post-Query |
| `report_summary.json` | Maschinen-Summary |
| `console.log` | Lauf-Log |

Tool: `tools/t8006_ibss_handoff_001.py`
