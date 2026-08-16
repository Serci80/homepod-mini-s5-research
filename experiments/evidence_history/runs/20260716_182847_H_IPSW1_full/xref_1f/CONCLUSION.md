# H-IPSW-1f — Caller `isUsingWiredEthernet` (MsgSend)

**Stand:** 2026-07-16  
**Ergebnis:** ⚠ **teilweise BLOCKED** (Selector nicht im Symtab; `ipsw macho disass -s` findet Symbol nicht)

## Bereits ✔ (1b, bestätigt)
- Getter auf `MRDNetworkMonitor`
- Ownership: `MRDGroupSessionServer._networkMonitor`
- Implementierung: NWPathMonitor / `.wiredEthernet`

## Versuch 1f
| Methode | Outcome |
|---------|---------|
| `nm` ObjC-Symbole | leer für Wired/GroupSessionServer (stripped) |
| `ipsw macho disass -s '-[MRDNetworkMonitor isUsingWiredEthernet]'` | symbol not found |
| Prior `mediaremoted_callsite_candidates.txt` | nur Interface-/Property-Zeilen, keine Call-Sites |

## Urteil
Consumer-Call-Sites (wer *liest* und steuert AirPlay) bleiben **❓** ohne bessere ObjC-relative-selector-Auflösung oder Device-Log.  
Kein neues Live-A/B; Hypothese unverändert: Gate eher Group-Session/Eligibility-Pfad als direkter `listeningPort`-Toggle in AirPlayReceiver.
