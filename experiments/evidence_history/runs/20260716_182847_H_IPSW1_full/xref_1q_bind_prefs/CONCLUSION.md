# H-IPSW-1q — `CreateHTTPServer` / Bind / `updatePrefs`-Trigger

**Stand:** 2026-07-16  
**Basis:** `xref_1q_bind_prefs/` · Anschluss an 1p (USB→`stopServer` ❌)

**Hypothesen:**
1. Listener startet nicht, weil Bind unter NCM+WiFi scheitert (Advertiser/Resolve bleiben).  
2. `sysInfo_updatePrefs` wird unter Attach über einen USB-spezifischen Darwin-Notify neu getriggert.

---

## ✔ `updatePrefs`-Caller (geschlossen)

Xref `_sysInfo_updatePrefs` → genau:

| Caller | Log / Notify |
|--------|----------------|
| `…_block_invoke_4` | **„Prefs changed“** ← `com.apple.airplay.prefsChanged` |
| `…_block_invoke_5` | **„PSG info changed“** ← `com.apple.airplay.psgInfoChanged` |
| `…_block_invoke_8` | **„ManagedConfiguration settings changed“** |
| `…_handlePersistentGroupPrefsChanged` | Persistent Group |
| `APReceiverSystemInfoCreate` | Init |

`psgInfoChanged`-String nur in **AirPlayReceiver** + **AirPlaySender** — kein USB/NCM/HostAttached-Poster.

**Verdict:** Kein USB-spezifischer `updatePrefs`-Trigger. Jeder Kill über diese Route setzt weiter voraus, dass **`"enabled"` / MDM** beim Re-Read `IsAirPlayEnabled==0` liefert (Writer-Frage = 1o).

---

## ✔ `CreateHTTPServerForPort`

| Fakt | Beleg |
|------|-------|
| Einziger Caller | `__StartOrStopServersIfNeeded` (nach `IsAirPlayEnabled≠0`) |
| Start-Log | *„Starting HTTP server on port %d“* |
| Bind | via importiertem `HTTPServerCreate` / `__HTTPServerControl` (CoreUtils) — nicht in APR selbst |

String *„Failed to bind to IPv4 configured port“*: in APR vorhanden, aber **kein** Xref in `__CreateHTTPServerForPort`; Kontext-Strings zeigen **Multicast-Probe**-Pfad → ❌≠ RTSP-Listener-Gate.

`RestrictToInfraAdvertising`: Property in APR + PBS-Setter — Advertiser-Policy, nicht `__StopServers`.

---

## Einordnung

| Label | Aussage |
|-------|---------|
| **BEWIESEN** | Ohne `IsAirPlayEnabled≠0` gibt es keinen `CreateHTTPServer`-Versuch. |
| **BEWIESEN** | `updatePrefs`-Trigger-Menge enthält **kein** Mac-USB-Signal. |
| **❌** | Hypothese „NCM-Multi-Iface → APR-Bind-Fail string → kein :7000“ als APR-lokaler Mechanismus. |
| **❓** | Bind-Fail **innerhalb** CoreUtils `HTTPServer*` unter Dual-Stack/NCM — nicht in dieser Runde disasm’t. |
| **→** | Mechanischer Kill unter Mac-USB+Wandnetzteil bleibt: **Prefs/`IsAirPlayEnabled`** (Writer jenseits InsufficientPower ❓) oder **HTTPServer/CoreUtils**-Schicht. |

---

## Nächster Schritt (1r)

1. CoreUtils `HTTPServerCreate` / Listen-Bind: Interface-Filter, `RestrictToInfra`, Primary-Iface.  
2. Live (wenn Tooling): bei Mac-Attach mit Wandnetzteil Log `Prefs changed` / `AirPlay enabled:` / `Starting HTTP server` — unterscheidet Prefs-Kill vs. nie-Start vs. CoreUtils-Bind.  
3. Parallel nur wenn Prefs-Log fehlt: wer außer 1o noch `"enabled"` schreibt (HPSD-Keys erneut ausschließen — schon 1o).
