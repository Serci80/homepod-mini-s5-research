# H-IPSW-1c — Caller/Writer: Wired-Pfad → AirPlay

**Stand:** 2026-07-16  
**Basis:** Extrakte `20260716_182847_H_IPSW1_full` + `xref_1c/`

## ✔ bestätigt

### Writer `IsWiredLink`
| | |
|--|--|
| Klasse | `APRKStreamRenderer` in **AirPlayReceiverKit** |
| Setter | `-[APRKStreamRenderer setIsWiredLink:]` @ `0x1bb318990` |
| Log | `"Wired link set to %s for renderer %{ptr}."` |
| Property-Key | `_kAPReceiverUIControllerProperty_IsWiredLink` (AirPlayReceiver → Kit import) |
| Ivar | `_isWiredLink` |

### „direct wired link“ im Receiver
| | |
|--|--|
| String | `"%{ptr}: direct wired link on %@"` @ `0x1aa5da9e0` |
| Einzige Xref in AirPlayReceiver | `__HandleHTTPConnectionMessage + 1120` (`0x1aa419144`) |
| Kontext | Nach Transport-/Interface-Check (`bl` → `cbz w0`); Log nur wenn Check ≠ 0 |
| Nähe | Signatur-String zu `APReceiverRequestProcessorAirPlayCreate(..., NetTransportType, ...)` |

### `isUsingWiredEthernet` (unverändert 1b)
- `MRDNetworkMonitor` + `NWPathMonitor` / `.wiredEthernet`
- Owner: `MRDGroupSessionServer`
- DSC-String-Suche: **kein** zweites Image mit diesem Selector-String → Consumer außerhalb `mediaremoted` ❓ oder Swift ohne Selector-Export

## ⚠ wahrscheinlich
- `IsWiredLink` und HTTP-„direct wired link“ beschreiben **Session-/Transport-Verdrahtung** (AirPlay over link), nicht zwingend denselben Mechanismus wie Browse/RTSP-Gate unter Mac-USB.
- Gate-Kandidat bleibt eher **NWPath wired (NCM)** als `homepodDemoMode`.

## ❓ unbekannt
- Wer ruft `setIsWiredLink:` auf (Property-Observer vs. UIController-Callback) — `ipsw dyld xref` auf Stub/IMP in diesem Cache unzuverlässig (ObjC relative selectors).
- Ob `NetTransportType` USB-NCM einschließt.
- Ob `isUsingWiredEthernet` den RTSP-Listener steuert (kein Caller außerhalb der Klasse belegt).

## ❌ widerlegt
- `IsWiredLink` sei „nur Key ohne Implementierung“ — Setter+Ivar+Log existieren in AirPlayReceiverKit.

## Leitfrage (usbliter8)
Dieses IPSW-Stück erklärt **Consumer-Gate-Software**, nicht DFU/`0x1227`.  
Für usbliter8 bleibt Blocker: **kein Consumer-DFU** — Hardware-Anforderungen weiter aus **usbliter8-Code** ableiten, nicht aus AirPlay-Strings.
