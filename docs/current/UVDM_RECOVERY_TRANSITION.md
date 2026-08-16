# UVDM Recovery Transition (Phase 3.2)

## Ergebnis

**BootedOS / AppleUVDM-only → USB-Recovery `0x1281` läuft nicht über AppleUVDM.**

Der belegte Host-Pfad ist:

**usbmux → Lockdown Request `EnterRecovery` → `AMDeviceEnterRecovery`**  
(typisch ausgelöst von `AMPDevicesAgent` / Configurator / eigenem MobileDevice-Client).

Detail: [`artifacts/uvdm_recovery_transition/REPORT.md`](../artifacts/uvdm_recovery_transition/REPORT.md)  
Vorarbeit EnterRecovery: [`docs/RECOVERY_CALL_GRAPH.md`](RECOVERY_CALL_GRAPH.md), [`docs/RECOVERY_CONFIRMED.md`](RECOVERY_CONFIRMED.md)

---

## Missionsfragen

| Frage | Antwort |
|-------|---------|
| `mUFC` nur UVDM enable/disable? | **Ja** (`setUVDMMode`) |
| `resetAccess` nur Endpoint-Reset? | **Ja** (`aUFC` + Reset-Flag) |
| Separates Reboot-to-Recovery? | **Ja** — Lockdown `EnterRecovery` (+ optional MDRemote `rebootDeviceToRecovery…`) |
| Recovery über AppleUVDM? | **Nein** |

---

## Softwarepfad (kanonisch)

```
Finder / Configurator / Tool
  → AMPDevicesAgent  (LaunchAgent com.apple.AMPDevicesAgent)
       oder MobileDeviceKit / enter_recovery_once
  → MobileDevice.framework
       AMDeviceConnect + AMDeviceStartSession
       AMDeviceEnterRecovery
         → _send_enter_recovery
         → MessageDict Request = "EnterRecovery"
         → lockconn_send_message (usbmux)
  → Gerät wechselt in iBoot Recovery
  → USB Re-Enum: 0x12B0 → 0x1281
```

**Befehl unmittelbar vor Re-Enumeration:** Lockdown-`EnterRecovery` (nicht UVDM FourCC, nicht UserClient-Selector).

Bei voller Finder-Wiederherstellung danach: `AMRestorableDeviceRestore*` → Zwischen-PID **`0x12AC`** (RestoreOS) → zurück **`0x12B0`**.

---

## UVDM-APIs vs. Recovery

| Mechanismus | Schicht | Wirkung auf USB-PID |
|-------------|---------|---------------------|
| `setUVDMMode` / `mUFC` | Kernel Ace / PD-UVDM | **keine** Recovery-Enum |
| `resetAccess` / `aUFC\|2` | Kernel Ace Access | **keine** Recovery-Enum |
| AppleUVDMLib Access/Stream | Userspace IOKit | braucht Entitlement; **kein** Recovery |
| `AMDeviceEnterRecovery` | Lockdown | **`0x1281`** (**BELEGT**) |

`AppleUVDMLib` exportiert **kein** `setUVDMMode`/`resetAccess`. Mode/Reset existieren nur im Kernel-Ace; kein Consumer-Caller für Recovery.

---

## Akteure

| Rolle | Pfad / Symbol |
|-------|----------------|
| Primär-API | `MobileDevice` → `AMDeviceEnterRecovery` |
| Finder-Restore-Agent | `…/AMPDevicesAgent` (importiert EnterRecovery + `AMRestorableDeviceRestore`) |
| Configurator | `cfgutil enter-recovery`, `MobileDeviceKit`, `ACUEnterRecoveryServiceRequest` |
| Alternativ-Reboot | `AMRestorableDeviceRebootToRecovery` → `rebootDeviceToRecoveryForUUID:type:` |
| UVDM (nicht Recovery) | `AppleUVDMAceInterface::{setUVDMMode,resetAccess}` |

CSV: `artifacts/uvdm_recovery_transition/transition_actors.csv`

---

## Abgrenzung AppleUVDM-only

Ein Gerät, das nur über den UVDM-Transport (CC/PD) sichtbar ist **ohne** usbmux/Lockdown (`0x12B0`-Composite), kann diesen Host-Pfad **nicht** nutzen, solange kein Lockdown-Kanal existiert. UVDM-Mode/Reset ersetzen **EnterRecovery nicht**. Auf Consumer-macOS fehlt zudem ein berechtigter UVDM-Client (Phase 3.1).
