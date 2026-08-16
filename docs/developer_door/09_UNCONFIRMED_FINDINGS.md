# 09 — Unconfirmed Findings

## STARKER HINWEIS

- Ein signiertes/bekanntes Developer-Image existiert geräteseitig im Lookup-Sinne (Complete + ImageSignature), **ohne** dass der Mount-Zustand bewiesen ist.
- Personalization-Pipeline ist teilweise ansprechbar (Nonce/Identifiers), aber Manifest-Query scheitert.

## OFFEN

- Ob jemals ein Developer Disk Image aktiv gemountet war oder nur Metadaten/Signaturen vorliegen.
- Ob `Status=Complete` bei Lookup jemals mit einem Mount-Event korreliert (kein Mount-Log).
- Ob ReceiveBytes-Pfad zu einem vollständigen Image-Transfer führen kann (nur Ack/Fehler getestet).
- Ob ein externes/anderes Host-DDI die `enableddiservices`-Tür öffnen würde.
- Exakter Zeitpunkt der erstmaligen Aktivierung von Developer Mode.
- Ob Create Service Connection (CoreDevice) denselben Image-Mounter erreicht wie SecureStart.
