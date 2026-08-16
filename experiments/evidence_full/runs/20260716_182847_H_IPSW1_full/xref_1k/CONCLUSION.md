# H-IPSW-1k — Advertiser/Listen-Steuerung in AirPlayReceiver

**Stand:** 2026-07-16  
**Basis:** Strings/Symbole `AirPlayReceiver` + `AirPlayReceiverKit` (`xref_1k/`)

## ✔ Steuer-API (Receiver)

| Symbol / String | Rolle |
|-----------------|-------|
| `_CreateAndStartAdvertiser` / `_RestartAdvertising` / `_UpdateAdvertiserInfo` | Advertiser-Lifecycle |
| `_StartServers` / `_StopServers` | HTTP/RTSP-Server an/aus |
| `disableAdvertiser` | **expliziter Suppress-Hebel** (String) |
| `startAdvertising` / `stopAdvertising` / `restartAdvertisingIfNecessary` | Feinschaltung |
| `APAdvertiserStart` / `APAdvertiserStop` | Exported Advertiser-API |
| `kAPAdvertiserCreationOption_ListeningPort` | Port an Advertiser gekoppelt |
| `listeningPort` | in Receiver + Kit |

## ✔ Kit (tvairplayd-Pfad)
`startReceiverServerWithSupportedRenderingModes:` → `_startReceiverServerWithSupportedModesMask:`  
Alt-Bonjour/Advertising-APIs oft „not supported on this platform“.

## ⚠ Einordnung zum Mac-USB-Gate
- Browse↓ / RTSP↓ unter Mac-USB passt mechanisch zu **Advertiser stop** und/oder **`_StopServers`** / fehlendem Listen.
- Wer `disableAdvertiser` setzt (Policy-Caller): weiter ❓ — Kandidat-Sensor bleibt NCM→`wiredEthernet`, aber Consumer nicht in mediaremoted-Methlist (1i).

## Nächster Analyse-Schritt
Xrefs/Disasm um `disableAdvertiser` und `_StopServers` (wer ruft).
