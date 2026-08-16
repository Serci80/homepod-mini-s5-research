# H-IPSW-1i — Wer liest `isUsingWiredEthernet`?

**Stand:** 2026-07-16  
**Quelle:** `xref_1b/mediaremoted_objc_full.txt` (vollständiger ObjC-Dump)

## ✔ Befund

| Symbol | Vorkommen im Dump |
|--------|-------------------|
| `-[MRDNetworkMonitor isUsingWiredEthernet]` | nur Klassen-eigene Getter/Property |
| `-[MRDGroupSessionServer networkMonitor]` | Accessor auf `_networkMonitor` |
| Andere Klassen mit `isUsingWiredEthernet` im Methname | **keine** |

`MRDGroupSessionServer`-Methodenliste: XPC/Group-Session/Eligibility/Assertions/Proximity — **kein** `path*`, `wired*`, `networkDid*`.

## ⚠ Einordnung
- Ownership des Monitors durch GroupSessionServer ✔ (1b)
- **Direkter** ObjC-Consumer der Wired-Property außerhalb der Klasse: **nicht** im Methlist sichtbar
- Mögliche Erklärungen: relative `objc_msgSend`-Selector ohne eigenen Methname-Eintrag beim Caller; Swift; nur Diagnose/XPC-Export; Gate sitzt **außerhalb** dieses Pfads

## Urteil zur RTSP-Kette
| Aussage | Label |
|---------|-------|
| Monitor existiert und mappt NWPath `.wiredEthernet` | ✔ |
| GroupSessionServer *steuert* nachweislich RTSP via Wired-Property | ❓ abgeschwächt → eher **SPEKULATION** |
| NCM→`wiredEthernet`-Klassifikation (1h) | ✔ bleibt gültig |
| Lockdown/TimeSync-Keys als Gate | ❌ (1h) |

## Nächster Schritt (Analyse)
Gezielte Disasm von `-[MRDNetworkMonitor startWithQueue:]` / Path-Handler (IMPs über methname-Offset), nicht weiterer Full-Dump.
