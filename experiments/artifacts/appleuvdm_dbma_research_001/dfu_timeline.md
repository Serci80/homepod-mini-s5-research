# DFU-Zeitachse — Primärartefakt 2026-08-06

**Auftrag:** APPLEUVDM_DBMA_RESEARCH_001  
**Quelle:** Operator-Log + `/Users/<USER>/Desktop/HomePod_DFU_Logs/20260806_181933/`  
**Gerät:** `<YOUR_UDID>` / AudioAccessory5,1 / b520ap / t8006  
**Host:** J713AP (Mac type im Tool), `Mac16,12`, macOS 26.2 (25C56)

Alle Zeiten UTC, sofern nicht anders notiert. Labels: **FAKT** / **STARKE INFERENZ** / **HYPOTHESE** / **UNBEKANNT**.

---

## 1. Primärlauf (BootedOS → SecureROM-DFU)

| Zeit (UTC) | Ereignis | Label | Beleg |
|------------|----------|-------|-------|
| 16:18:30 | Status-Poll startet | FAKT | Operator-Log |
| 16:18:58 | `macvdmtool: OK`; `idevice_id` = `<YOUR_UDID>`; ProductType `AudioAccessory5,1`; `AppleUVDM HomePod: true`; Status **HomePod BootedOS erkannt**; geplanter Befehl `macvdmtool dfu` | FAKT | Operator-Log |
| 16:19:05–16:19:31 | Zweiter Status-Poll: identisch BootedOS + AppleUVDM true | FAKT | Operator-Log |
| 16:19:33 | `=== DFU-Lauf (genau einmal) ===` | FAKT | Operator-Log |
| 16:19:59 | Admin-Dialog für `macvdmtool dfu` gestartet | FAKT | Operator-Log |
| 16:20:07 | macvdmtool-Ausgabe komplett (stdout/stderr-Block) | FAKT | `macvdmtool_dfu.txt`, Operator-Log |
| ⊆ 16:20:07 | HPM gefunden: `…/hpm0@C/AppleHPMARMSPMI`; Connection **Source**; Status **APP** | FAKT | `macvdmtool_dfu.txt` |
| ⊆ 16:20:07 | Unlocking… **OK** | FAKT | Tool + Log |
| ⊆ 16:20:07 | Entering DBMa… Status **DBMa** | FAKT | Tool + Log |
| ⊆ 16:20:07 | Perform `0x12` / Action `0x0106`: TX `0x05ac8012 0x00000106 0x80010000` | FAKT | Tool + Log |
| ⊆ 16:20:07 | RX status `0x25` (SOP nibble=2, object_count=5); RX `0x05ac8052` + `0x44440000` + 3× Zero; Reply **ACK**; Command ID `0x12` | FAKT | Tool + Log |
| ⊆ 16:20:07 | Tool: `OK`; Exiting DBMa… **OK**; Wrapper: `VDM ACK erkannt: true` | FAKT | Log + `result.json` `vdmAck: true` |
| 16:20:07 | Verifikation `irecovery -q` gestartet (max 20 s) | FAKT | Operator-Log |
| 16:20:09 | `irecovery`: **MODE: DFU**, CPID `0x8006`, PRODUCT `AudioAccessory5,1`, MODEL `b520ap`, ECID `<YOUR_ECID>`, SRTG `iBoot-3988.0.0.2.12` | FAKT | `irecovery_verify.txt`, `result.json` |
| 16:20:09 | `overallSuccess: true`; Logdir `…/20260806_181933` | FAKT | `result.json` |

### Zwischen ACK und irecovery (~2 s)

| Aussage | Label |
|---------|-------|
| Zwischen Tool-ACK-Zeitstempel 16:20:07 und irecovery-Treffer 16:20:09 liegen ≈2 s | FAKT (Zeitstempel) |
| In diesem Fenster: Ziel-Reboot aus audioOS/iBoot-Pfad in SecureROM-DFU, USB-Reenumeration als DFU-Gerät, Host-Stack erkennt es für `irecovery` | STARKE INFERENZ (Asahi: „device reboots in DFU mode“; Primärartefakt bestätigt Endzustand) |
| Exakte Dauer Soft-Reset vs. USB-Attach vs. `irecovery`-Poll-Intervall | UNBEKANNT |
| PD-Renegotiation fand statt | HYPOTHESE verworfen zugunsten Asahi-Doku („no PD renegotiation“) für Action `0x0106` — am HomePod **nicht** separat gemessen → für HomePod: **UNBEKANNT** (Messung fehlt), Asahi-Mac: **FAKT** in öffentlicher Doku |

---

## 2. macvdmtool-interner Ablauf (innerhalb 16:20:07)

Reihenfolge laut Quellcode `main.cpp` + beobachteter Ausgabe (**FAKT** Codepfad; Zeiten innerhalb des Blocks **UNBEKANNT**/subsekundär):

1. `GetUnlockKey()` → Mac type `J713AP` (4-Zeichen-Key aus IOPlatformExpertDevice-Name)
2. `FindDevice()` → AppleHPM RID=0 → `AppleHPMARMSPMI`
3. Reg `0x3f`: Connection Source
4. Reg `0x03`: Status `APP` → nicht schon DBMa
5. `UnlockAce`: Command `'LOCK'` + Key → OK
6. Command `'DBMa'` + `"\x01"` → Status `DBMa`
7. `DoDFU` → `DoVDM` → `DoVDMEx`: Ace-Command `'VDMs'` mit 3 Wörtern
8. Poll Reg `0x4d` bis RX-Status wechselt; parse 5 Wörter; ACK-Check `header == request|0x40`
9. Destructor: `'DBMa'` + `"\x00"` → Exiting OK

---

## 3. Kontrollartefakt Dry-Test (18:21 UTC)

| Zeit | Ereignis | Label |
|------|----------|-------|
| 18:21:10 | DRY-TEST (kein DFU, kein sudo) | FAKT |
| 18:21:36 | `macvdmtool: OK` (Binary vorhanden); `idevice_id: (leer)`; `AppleUVDM HomePod: false`; Status **Kein HomePod erkannt**; `macvdmtool dfu` **nicht** ausgeführt | FAKT |
| 18:21:36 | `result.json`: `dryRun: true`, `irecoveryModeDFU: false`, `vdmAck: false`, `overallSuccess: false` | FAKT |
| Ursache leer: Gerät noch SecureROM-DFU (kein usbmux/`0x12B0`) und/oder physisch getrennt und/oder anderer Port | STARKE INFERENZ (passt zu DFU-Endzustand ~2 h zuvor; Dry-Test führte **kein** `irecovery` aus) |
| Ob AppleUVDM-IOKit-Knoten in SecureROM-DFU absent sind | HYPOTHESE (Dry-Test misst App-Flag, nicht Voll-IOReg) |

**Hinweis:** `app_console.txt` im Dry-Test-Ordner enthält auch ältere Zeilen aus dem 16:18-Lauf (Append/Copy). Für den Dry-Test gelten die expliziten 18:21-Zeilen und `result.json`.

---

## 4. Endzustand (nicht vermischen)

| Zustand | USB/API-Merkmal | Dieses Artefakt |
|---------|-----------------|-----------------|
| BootedOS | usbmux / typ. PID-Kontext `0x12B0`; `idevice_id` | Vor 16:20:07 **FAKT** |
| Recovery | oft `0x1281` | **nicht** beobachtet |
| SecureROM DFU | `irecovery` MODE DFU; CPID `0x8006`; kein klassisches Mux | Ab 16:20:09 **FAKT** |

**FAKT Endzustand Primärartefakt:** `MODE: DFU` · `CPID: 0x8006` · `PRODUCT: AudioAccessory5,1` · `MODEL: b520ap`.
