# Open / Unknowns — HOMEPOD_ACE_FIRMWARE_HUNT_001

1. **UNBEKANNT:** Exakter Flash-/Update-Kanal trotz DT `usbc-flash-update: 1` und Personality `HPM,24`.
2. **UNBEKANNT:** Ob verschlüsselte OS-AEA irgendwo ein HPM-FW-File ohne Manifest-Key enthält (mtree zeigte keine klaren Pfade).
3. **UNBEKANNT:** HomePod-Ace-ROM-Inhalt (ZACE-String, AppleVDM-Tabellen) — kein Dump.
4. **HYPOTHESE:** FW nur ROM + seltene Factory/Host-Updates außerhalb Consumer-IPSW.
5. **UNBEKANNT:** Unterschied CD3217-FW-Revision HomePod vs. Mac Ace2 (t8012).
6. **STARKE INFERENZ / offen:** Ob Soft-DFU/`0x0106` Ace-seitig nur AP-Reset triggert ohne Ace-FW-Wechsel.

Keine Dispatcher-Vollrekonstruktion ohne Image.
