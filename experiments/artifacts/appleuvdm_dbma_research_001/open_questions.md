# Open Questions — APPLEUVDM_DBMA_RESEARCH_001

Nur Punkte, die nach Auswertung von Primärartefakt, lokalem Quellcode und öffentlichen Quellen **offen** bleiben.

---

## Protokoll / Frames

1. **UNBEKANNT:** Exakte Bitbedeutung der unteren 14 Bits in Connection/Line-State `0x4444` / `0x444c` / `0x4474` (Asahi: LineState „not well known“).
2. **UNBEKANNT:** Live-`0x11` Action Info für `0x0106` am Referenz-HomePod (Asahi sagt `8001`; Tool hardcodiert — nicht am Gerät verifiziert in diesem Auftrag).
3. **UNBEKANNT:** Ob HomePod bei `0x0106` PD neu verhandelt (Asahi Mac: nein) — hier nicht gemessen.
4. **HYPOTHESE:** Ob `0x4444` vs. `0x4474` Geräteklasse, Orientierungs-Bits oder Mux-Zustand kodiert.

## Ziel-Identität

5. **UNBEKANNT:** Welcher Firmware-Block am HomePod den Perform-ACK mit Line-State baut (Ace-Firmware vs. AP-assistiert).
6. **UNBEKANNT:** Exakter Ace/HPM-Chip auf AudioAccessory5,1 (CD321x-Variante).

## Wirkung / Gates

7. **STARKE INFERENZ / offen messbar:** Warum Forschungs-HomePod (`…<DEVICE_ID_FRAGMENT_REDACTED>…`) nach `0x0106`/`0x0606` ACK **ohne** USB-Enum blieb, Referenz (`…<REDACTED_DEVICE_ID>…`) nach `0x0106` SecureROM-DFU zeigte — vermuteter Gate: `TransportsActive` USB2 vs. CC-only (siehe ältere Reports); kausaler Beweis pro Bit **offen**.
8. **UNBEKANNT:** Ob `0x0606` am Referenzgerät nach erfolgreichem `0x0106` noch sinnvoll/nötig ist (nicht getestet; Perform verboten in diesem Auftrag).

## Kontrollartefakt

9. **UNBEKANNT:** Ob Dry-Test 18:21 noch SecureROM-DFU sah oder Kabel fehlte — `irecovery` nicht ausgeführt.
10. **UNBEKANNT:** Ob AppleUVDM-IOService in SecureROM-DFU grundsätzlich fehlt oder nur die App-Heuristik greift.

## Tool / Upstream

11. **UNBEKANNT:** Ob generisches `perform 0x0106` (Info-Packing ein Wort) am HomePod dasselbe wie Legacy-`dfu` (zwei Wörter) bewirkt.
12. **UNBEKANNT:** Vollständige Action-List des Referenzgeräts in BootedOS (kein Query in diesem Auftrag).

## Policy

Alle Punkte oben sind **nur durch Lesen/vergleichbare Artefakte** offen — keine Live-VDM zur Klärung in diesem Auftrag.
