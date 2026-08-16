# SYNTHESIS — Mac-USB → Writer-Kante (nach 1o–1r)

**Stand:** 2026-07-16

## Geschlossene Negativ-Menge

| Hypothese | Status |
|-----------|--------|
| HostAttached/NCM → `setEnabled:` / `enableAirPlay:` | ❌ (1o) |
| USB → Control `"stopServer"` | ❌ (1p; SimulateUserStop=Group) |
| Multi-Iface APR-Bind-Fail | ❌ (1q) |
| CoreUtils HTTPServer Iface-Filter | ❌ (1r; `ServerSocketPairOpen` überall) |

Listener-Kill ohne Finalize = **nur** `IsAirPlayEnabled==0` (Prefs) oder `"stopServer"` oder Finalize.

## ✔ Kausalkette Mac-USB → Prefs (HomePod mini, ein USB-C)

HomePod mini exponiert **einen** USB-C-Port (HW-008).  
„Mac-USB“ = Mac als **Datenhost und VBUS-Source** (Sink≈500 mA).  
„Power-only“ = Netzteil **ohne** Host-Enum (anderer Betriebsmodus desselben Ports).

```
Mac steckt / enumeriert 0x12B0
        │  VBUS vom Mac, Sink≈500 mA, oft Orange-LED
        ▼
AppleSMC 'ACSt' bit2 clear  →  insufficientPowerToBoot == YES
        ▼
HPAInsufficientPower (Timer)
  → applyInsufficientPowerState:YES
  → activity subsystem:1 enabled:NO
        ▼
-[SBSoundBoard enableAirPlay:NO]
  → com.apple.airplay / enabled=0 + prefsChanged
        ▼
sysInfo_updatePrefs → IsAirPlayEnabled=0
  → __StopServers → kein listen :7000
```

| Label | Aussage |
|-------|---------|
| **BEWIESEN** | Writer + Prefs→Stop-Kette (1l–1o). |
| **BEWIESEN** | Mini: ein Port; Mac-Betrieb = Sink 500 mA (HW-008). |
| **BEWIESEN** | InsufficientPower→Subsystem AirPlay aus (1o Disasm). |
| **WAHRSCHEINLICH** | Orange-LED unter Mac = InsufficientPower-UI (`drawSurface`). |
| **❓ Rest** | Empirie: Log `insufficientPower` / `AirPlay enabled:` beim Mac-Steck — soft ohne syslog-Tooling. |

**Kein zweiter „unbekannter IPC“ nötig** für den Standard-Mac-USB-Fall: die fehlende Kante war Power/SMC, nicht HostAttached.

## Was damit *nicht* behauptet wird

- Fremdhost mit **eigener** ausreichender PD-Versorgung + Daten (H-PROP-1) — ungetestet.  
- Ob ein PD-fähiger Host ≥18/20 W denselben Flip verhindert — ❓.

## Tooling

`idevice*` / `pymobiledevice3` fehlen → Live-Log-Bestätigung soft-BLOCKED bis Installation (Master-Entscheidung).
