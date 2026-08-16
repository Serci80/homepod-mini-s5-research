# H-IPSW-1r — CoreUtils `HTTPServer*` Bind / Interface

**Stand:** 2026-07-16  
**Basis:** `xref_1r_httpserver/` · CoreUtils aus DSC 23L471

## ✔ Listen-Pfad

```
IsAirPlayEnabled ≠ 0
  → __CreateHTTPServerForPort
  → HTTPServerCreate + HTTPServerSetDispatchQueue
  → (Start) HTTPServer_Start
       → ServerSocketPairOpen   (Dual-Stack-Sockets)
       → __HTTPServer_SetupListener  (dispatch_source read; optional SocketSetQoS / SocketSetP2P)
  → Log: "Listening on port %d"
```

## ✔ Kein USB-/Iface-Filter in CoreUtils-HTTPServer

| Prüfung | Ergebnis |
|---------|----------|
| `SetupListener` | QoS + optional P2P-Sockopt — **kein** `bind()` an Named Interface / NCM |
| Socket-Erzeugung | `_ServerSocketPairOpen` — generisch |
| Strings USB/HostAttached/NCM in HTTPServer-Pfad | ❌ |
| APR setzt HTTPServer-Property für Interface | nur Create + Queue; Start über Control-Async |

**Verdict:** Wenn RTSP auf **WiFi und NCM** `ECONNREFUSED` liefert, lauscht der HTTPServer **gar nicht** — nicht „falsches Interface“. Das deckt sich mit Live (Decision Chain: beide zu).

## Einordnung Kette

```
Mac-USB (+ Wandnetzteil)
        │
        ▼  ❓ einzig offene Kante
IsAirPlayEnabled == 0   (oder nie Start / StopServers)
        │
        ▼
kein HTTPServer listen :7000   ← 1r: nicht Iface-Bind
```

Nebenpfade abgebrochen: APR-Bind-Fail-String (1q), CoreUtils-Iface-Filter (1r), USB→stopServer (1p), HostAttached→Writer (1o).

## Nächster Schritt

**Empirie vor weiterem Blind-Xref:** Live-Log bei Mac-Attach mit Wandnetzteil:
- `Prefs changed` / `AirPlay enabled:` / `Starting HTTP server` / `Listening on port`
- bzw. InsufficientPower-Logs

Ohne Tooling (`idevice*`/syslog) → **BLOCKED soft**; alternativ weiter: alle `notify_post(com.apple.airplay.prefsChanged)`-Poster DSC-weit (bereits 1n/1o: SoundBoard/PBS/HPSD/MC) auf unbekannte Keys vs. `"enabled"`.
