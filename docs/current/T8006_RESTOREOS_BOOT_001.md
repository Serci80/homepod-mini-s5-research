# T8006_RESTOREOS_BOOT_001

**Ziel:** Vom laufenden **iBEC-Recovery** (`0x1281`) kontrolliert bis **RestoreOS** (`0x12AC`) booten — Stopp bei `0x12AC`, **keine** ASR-/Ramrod-Session.  
**Gerät:** AudioAccessory5,1 / b520ap / CPID `0x8006` / ECID `<REDACTED_DEVICE_ID>`  
**IPSW:** `AudioAccessory5,1_26.6_23L773_Restore.ipsw` · Erase · Build **23L773**  
**Artefakte:** `artifacts/t8006_restoreos_boot_001/`  
**Tools:** `tools/t8006_restoreos_boot_001_attempt*.py`

Labels: **FAKT** | **STARKE INFERENZ** | **UNBEKANNT**

---

## Ergebnis

**NICHT ERREICHT — kein `0x12AC`.**  

Mehrere vollständige Upload-Ketten (TrustCache/Firmwares → Ramdisk → DeviceTree → SEP → Kernel → `bootx`) liefen mit **Command-ACK `rc=0`** (inkl. `devicetree`). USB blieb durchgehend bei **`0x1281`**. Keine Bus-Lücke, kein RestoreOS. **Keine** ASR-/Ramrod-Session gestartet — FAKT.

Gerätstand nach letztem Lauf (Attempt 10): weiter **Recovery / iBEC** `0x1281`.

---

## 0. Preflight — FAKT

Startzustand (Auftrag):

| Feld | Wert |
|------|------|
| PID | `05AC:1281` |
| MODE | Recovery |
| Stage | **iBEC** (`build-version=iBoot-13822.120.5`, kein `SRTG`) |
| Product | Apple Mobile Device (Recovery Mode) |

Während der Versuche rotierte die NONC mehrfach (iBEC-Refresh). Letzte Session-NONC: `<YOUR_APNONCE>` / SNON `<YOUR_SEPNONCE>` · IBFL `0x3d`.

Quellen: `pre_irecovery_q.txt`, Attempt-Preflights unter `attempt*/`.

---

## 1. RestoreLogo — FAKT

| Feld | Wert |
|------|------|
| `RestoreLogo` in Erase-Manifest | **MISSING** |
| Aktion | nur dokumentiert, **nicht** gesendet |
| Alternative | `setpicture`/`bgcolor` nicht genutzt |

`restore_logo_note.json`

---

## 2. BuildIdentity / Komponenten — FAKT

| Manifest-Key | Pfad | Personalize | Rolle |
|--------------|------|-------------|--------|
| RestoreRamDisk | `094-97887-085.dmg` | ja | `ramdisk` |
| RestoreDeviceTree | `Firmware/all_flash/DeviceTree.b520ap.im4p` | ja | `devicetree` |
| RestoreKernelCache | `kernelcache.release.b520` | ja | vor `bootx` |
| RestoreSEP | `sep-firmware.b520.RELEASE.im4p` | ja | `rsepfirmware` |
| RestoreTrustCache | `094-97887-085.dmg.trustcache` | ja | `firmware` (IsLoadedByiBoot) |
| ACIBT / ACIWIFI / ANE / AOP / GFX / RestoreRTP / SIO | jeweilige Firmware-Pfade | ja | `firmware` (IsLoadedByiBoot) |

Personalisiert (letzter erfolgreicher TSS-Lauf, Größen):

| Komponente | Größe (B) |
|------------|-----------|
| RestoreRamDisk | 121 641 370 |
| RestoreKernelCache | 16 970 452 |
| RestoreSEP | 3 398 272 |
| ACIBT / ACIWIFI / … | siehe `component_stats.json` |
| RestoreDeviceTree | 28 406 |
| RestoreTrustCache | 13 084 |

---

## 3. TSS — FAKT

| Frage | Antwort |
|-------|---------|
| Ticket geholt? | **Ja** (pro gültigem NONC-Stand) |
| Ticket-Größe | **6511** B (`ApImg4Ticket.der`) |
| Kritischer Fehler (Attempt 3) | iBEC-Refresh **ohne** TSS-Neu holen → NONC rotiert → Firmware-Verify/Pipe — STARKE INFERENZ |
| Regel | TSS **nach** stabilem iBEC-NONC, vor Komponenten — FAKT aus Fehlversuchen |

---

## 4. Upload-Reihenfolge (kanonisch, Attempt 8–10) — FAKT

```
setenv auto-boot false / saveenv
[IsLoadedByiBoot…] → firmware   # inkl. RestoreTrustCache
RestoreRamDisk → ramdisk        # + Settle ~8 s
RestoreDeviceTree → devicetree  # ACK rc=0 (Attempt 8+)
RestoreSEP → rsepfirmware
setenv boot-args rd=md0 nand-enable-reformat=1 -progress
RestoreKernelCache              # Bulk
bootx  (b_request=1, einmal)    # Attempt 9/10 via pymobiledevice3
```

`upload_order.json` (Attempt 10).

---

## 5. `bootx` — FAKT

| Feld | Wert |
|------|------|
| Zeitpunkt (Attempt 10) | `2026-08-07T16:41:33.764521Z` |
| Befehl | `bootx` mit **`b_request=1`** (einmal) |
| Host-ACK | Transfer ohne Exception / bzw. `irecovery -c bootx` rc=0 |
| USB danach | **unverändert `0x1281`** |

Hinweis: `irecovery -c` nutzt API `irecv_send_command` (typisch **bRequest=0**); für Parität zu pymobiledevice3/`idevicerestore` wurde `b_request=1` separat getestet — ebenfalls **kein** `0x12AC`.

---

## 6. Timing `0x1281 → none → 0x12AC` — FAKT

| Metrik | Wert |
|--------|------|
| Dauer 0x1281 → none | **n/a** (keine Bus-Lücke) |
| Dauer none → 0x12AC | **n/a** |
| Dauer bootx → 0x12AC | **nicht eingetreten** (>120 s Watch) |

`usb_watch.json` / `timing.json`: durchgehend nur `['0x1281']`.

---

## 7. Postflight — FAKT

| Check | Ergebnis |
|-------|----------|
| USB PID | `0x1281` |
| `0x12AC`-Descriptoren | **nicht erfasst** (PID nicht erschienen) |
| `irecovery -q` | Recovery, iBEC-getenv weiter möglich |
| ASR / Ramrod / RestoreSession | **nicht gestartet** |

---

## 8. Versuchslog (Kurz) — FAKT

| Attempt | Kernpunkt | Outcome |
|---------|-----------|---------|
| 1 | Stock-Reihenfolge, USB-Watch parallel zu Bulk | `devicetree` Pipe; kein 0x12AC |
| 2 | präventives IRecv-Rebind | Access denied |
| 3 | iBEC-Refresh, TSS vor Nonce-Wechsel | früher Abbruch |
| 4–4c | Matching-TSS, Pipe-Suppress | volle Kette / bootx; kein 0x12AC |
| 5 | Minimal + langer ramdisk-Timeout | viele Pipes; kein 0x12AC |
| 6 | Clean iBEC, NONC unverändert, DT Pipe | Ramdisk OK; DT Pipe; kein 0x12AC |
| 7 | DT-Retry + Rebind | Access denied |
| **8** | **irecovery -f/-c**, DT **rc=0** | bootx rc=0; **kein 0x12AC** |
| 9 | wie 8 + `bootx` b_request=1 | kein 0x12AC |
| **10** | irecovery-Prechain, **Kernel+bootx gleiches IRecv** | DT OK; bootx b_request=1; **kein 0x12AC** |

---

## 9. Bewertung

| Aussage | Label |
|---------|--------|
| iBEC kann Restore-Komponenten laden (USB-ACK) | **FAKT** |
| Offizielle Komponentenliste aus Erase-Manifest ist bekannt | **FAKT** |
| Host-Pfad bis inkl. `bootx` ist ausführbar ohne ASR | **FAKT** |
| Übergang zu RestoreOS/`0x12AC` in dieser Session | **nicht beobachtet** |
| Ursache (Image-Reject vs. stiller Kernel-Fail vs. fehlende HomePod-Gate) | **UNBEKANNT** |
| Pipe-Error ≠ immer Fail (manchmal nur USB-ACK); DT-Overwrite durch SEP nach echtem DT-Fail ist fatal | **STARKE INFERENZ** |

Historischer Finder-Pfad `0x12B0→0x1281→0x12AC` bleibt belegt (`H-BOOT-006`) — STARKE INFERENZ: von **BootedOS**/Apple-Host-Stack fehlt hier ein Schritt oder Kontext, den Soft-DFU→iBSS→iBEC allein nicht ersetzt.

---

## 10. Artefakte

| Pfad | Inhalt |
|------|--------|
| `artifacts/t8006_restoreos_boot_001/*.personalized.img4` | personalisierte Komponenten |
| `ApImg4Ticket.der` / `tss_meta` (Attempt 8) | TSS |
| `component_stats.json` | Größen + SHA-256 |
| `upload_order.json` / `usb_watch.json` / `timing.json` | Attempt 10 |
| `attempt*/` | Rohläufe 1–9 |
| `docs/T8006_RESTOREOS_BOOT_001.md` | dieser Bericht |

---

## 11. Empfohlene nächste Schritte (nicht Teil dieses Auftrags)

1. Vergleich Host-Log eines **Finder**-Restores (`AMRestore*` / ASR) mit unserer Command-Sequenz.  
2. Prüfen, ob audioOS-Restore zusätzliche Policies (`Ap,LocalPolicy` / andere Variants) braucht.  
3. Serial/UART oder Apple-Host-Progress, ob `bootx` den Kernel startet und still zurückfällt.  
4. Frischer Soft-DFU→iBSS→iBEC-Zyklus, dann **ein** sauberer Attempt-10-Lauf ohne Zwischenversuche.
