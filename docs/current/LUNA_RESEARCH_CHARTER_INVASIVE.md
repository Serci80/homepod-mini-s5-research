# LUNA Research Charter – Erweiterte Freigabe (invasiv erlaubt)

**Gültig ab:** 2026-07-15  
**Gerät:** eigenen HomePod mini (`AudioAccessory5,1` / B520AP)  
**Zweck:** wissenschaftliche Trennung von Betriebszuständen und Hypothesen (nicht „Gerät wiederherstellen“ als Ziel, sondern Verhalten messen)

Dieses Dokument **ersetzt** frühere Projektregeln, soweit sie Restore/Recovery/Flash **untersagt** haben.  
Nicht-invasive Tests bleiben bevorzugt, solange sie die Hypothese trennen.

---

## 1. Freigabeumfang

| Erlaubt | Bedingung |
|---|---|
| BootedOS ↔ Recovery ↔ andere offiziell unterstützte Zustände | vollständige Baseline vorher; Timestamp-Protokoll |
| Restore / Flash mit **offizieller** Apple-Firmware | nur kompatible Builds; kein Jailbreak, keine unsigned Images |
| Firmware-Versionsvergleiche | nur wenn Image verfügbar + kompatibel |
| Voll-Logging USB / CoreDevice / MobileDevice / Boot | bei jedem Schritt |
| Automatisierte, reproduzierbare Testreihen | feste Skripte + evidence-Ordner |

| Weiterhin untersagt |
|---|
| Unsigned / modifizierte Firmware |
| Security-Bypass, Entitlement-Faking, Jailbreak |
| Passive Y-Kabel / VBUS-Basteln ohne Lab-Freigabe |
| Unprotokollierte Ad-hoc-Restores |

---

## 2. Pflichtprotokoll – jeder Flash/Restore/State-Wechsel

1. **Baseline vorher** (mind.):
   - Zeitstempel UTC+Lokal  
   - USB: `idProduct`, Speed, Interfaces, `UsbPowerSinkAllocation`  
   - CoreDevice: name, OS/Build, DevMode, DDI, pairing  
   - Lockdown global + battery (`HostAttached`, `TrustedHostAttached`, `ExternalConnected`)  
   - dns-sd: `_airplay`, `_raop`, `_hap`, `_companion-link` (HomePod-Instanz)  
   - LED-Notiz (Farbe/Blink)  
   - optional: Foto LED, `devicectl list`, remotectl list  
2. **Schritt mit Timestamp** (Befehl, Tool, erwarteter Übergang)  
3. **Capture nach Schritt** = gleiche Parameter wie Baseline  
4. **Diff** zu vorherigem Lauf + zu Referenzmatrix  
5. **Bei Abweichung:** Ursache analysieren, kennzeichnen BEWIESEN / WAHRSCHEINLICH / SPEKULATION  

**Evidence-Root:**  
`HomePod_Recovery_Research/evidence/runs/<YYYYMMDD_HHMMSS>_<run_id>/`  
mit `baseline/`, `steps/NN_<name>/`, `diff/`, `CONCLUSION.md`

---

## 3. Schlussfolgerungs-Labels (verbindlich)

Jede Aussage in Docs/Reports:

- **BEWIESEN** — direkten Mess-/Logbeleg  
- **WAHRSCHEINLICH** — starke Korrelation, Kausalität offen  
- **SPEKULATION** — plausible, ungetestet  

Keine undokumentierten Kausalketten.

---

## 4. Experiment-Gates (Priorität)

Invasive Schritte nur, wenn das Gate die offene Hypothese **tatsächlich** trennt.

| Gate | Hypothese | Invasiv? | Status |
|---|---|---|---|
| **G0 T1 Power-only** | PD/Versorgung vs. Host (Consumer-Profil) | nein (Netzteil) | **NÄCHSTER PFLICHTSCHRITT** – Datenlücke Arbiter HW-009 |
| **G1 Mac-USB Re-Baseline** | Reproduzierbarkeit des eingeschränkten Profils | nein | nach G0 |
| **G2 EnterRecovery** | USB-Descriptor/Power/Host in Recovery `0x1281` vs BootedOS | ja (State) | nur wenn G0/G1 nicht reicht oder Recovery-PD/Host-Frage |
| **G3 Finder Update/Restore** | Rückweg Recovery→BootedOS; Profil nach Re-Setup | ja (Flash) | nach G2 oder gezielte FW-Frage |
| **G4 FW-A/B** | Unterschiedliches Verhalten zwischen Builds | ja (Flash×N) | nur mit verfügbaren kompatiblen IPSWs |
| **G5 Charge-Through** | Kombi PD+Host | Adapter, nicht Flash | erst nach G0, explizites OK |

### Bekannte Vorbedingungen (BEWIESEN aus früherer Work)

- `AMDeviceEnterRecovery` → Recovery `0x1281` erreichbar (**BEWIESEN**)  
- Soft-Exit Recovery oft **fehlgeschlagen**; Return pfad = Finder Update/Restore (**BEWIESEN** historisch)  
→ Jeder G2-Lauf braucht **vorher** Zeitfenster + Bereitschaft für G3.

### HomeKit / Pairing

Restore löscht typischerweise Home-/Pairing-Zustand (**WAHRSCHEINLICH** aus Plattformverhalten; hier als Planannahme).  
Nach G3: Re-Pairing + neues Baseline-Set einplanen. Dokumentieren, nicht „überrascht“ sein.

---

## 5. Capture-Set (Minimal pro Schritt)

Skript-Name (geplant): `tools/capture_state_snapshot.sh` → schreibt nach `evidence/runs/...`

```
meta.json          # ts, run_id, step, operator note
usb_sp.txt         # system_profiler SPUSBDataType Homepod-fokussiert
usb_ioreg.txt      # ioreg HomePod + SinkAllocation
devicectl.txt      # list + details wenn erreichbar
remotectl.txt      # list
lockdown_global.*  # wenn BootedOS paired
lockdown_battery.*
mdns_airplay.txt
mdns_raop.txt
mdns_hap.txt
mdns_companion.txt
led_note.txt       # manuell
irecovery_q.txt    # bei Recovery erwartet: connect; BootedOS: fail
```

---

## 6. Was die Freigabe **nicht** ändert

- Arbiter-Befund bleibt: Ursache PD vs Host **nicht** bestimmt, bis **G0** vorliegt.  
- Restore ersetzt **nicht** den Power-only-Test für die Drossel-Hypothese.  
- Flash ohne Baseline = Verstoß gegen dieses Charter.

---

## 7. Sofortige nächste Aktion

1. **G0 ausführen** (Nutzer: physisch Netzteil; Agent: Captures vor/nach wenn Mac wieder dran).  
2. Auswertung → BEWIESEN/WAHRSCHEINLICH für (1)/(2)/(3).  
3. Erst dann G2/G3 calendarn, falls noch offen.

**Operator-Bestätigung nötig vor G2/G3:** explizites „Recovery jetzt“ / „Restore jetzt“, weil Soft-Exit unzuverlässig ist und HomeKit-Neu-Setup folgt.
