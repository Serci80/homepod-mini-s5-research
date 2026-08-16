# UVDM Host Capability – Phase 4.0

## Entscheidung

Ein normaler Apple-Silicon-Mac unter Consumer-macOS **kann** AppleUVDM **technisch hosten** (Kernel + Lib + live Endpoint), aber **nicht legitim als privilegierter Userspace-Client** ansprechen — es fehlt die Apple-signierte Komponente mit `com.apple.private.AppleUVDMUserClient.access`.

**HomePod-Recovery/Restore läuft über MobileDevice/Lockdown (`EnterRecovery` → `0x1281`), nicht über AppleUVDM.**

Vollbericht: [`artifacts/uvdm_host_capability_phase40/REPORT.md`](../artifacts/uvdm_host_capability_phase40/REPORT.md)

---

## Abschlussfragen

1. **Grundsätzlich UVDM-Host?**  
   Kernel/Lib/Endpoint: **ja** (**BELEGT**, live Protocol ID 4). Privilegiert Userspace: **nein** ohne Client.

2. **Was fehlt?**  
   Nur der **berechtigte Client** (Signatur + Entitlement). Kernel-/Restore-Stack für UVDM sind vorhanden; Restore für HomePod ist ein **anderer** Stack (AMP/MobileDevice).

3. **Client in Recovery / Configurator / IPSW?**  
   Cryptex, Configurator, AMP, MobileDevice: **nein** (**BELEGT**). HomePod-IPSW-Userspace: **nein** (Stichprobe). Recovery-Root offline: **UNBEKANNT** (nicht browsable). KC enthält ENT-String nur als **Gate**.

4. **Offiziell nachinstallieren?**  
   **Nein** auf Consumer-Workflows (**STARKE INFERENZ**). Ort des Clients: **HYPOTHESE** internes/Factory-Tooling.

5. **UVDM = Weg zu Recovery/DFU?**  
   **Nein** (**BELEGT**, Phase 3.2). Recovery = Lockdown; DFU = SecureROM/MRE.

6. **Kleinster legitime Test**  
   PID-Watch + ein EnterRecovery/Finder-Restore; UVDM nur beobachten.

7. **Mac-Änderungen**  
   Für Recovery: keine UVDM-Änderung nötig. Für UVDM-Access: nichts Erreichbares unter Full Security.

8. **Unerreichbar**  
   Private Entitlement-Signatur; Factory-UVDM-Client; MRE für `0x1227`.

---

## Entscheidungsmatrix (kurz)

| Weg | Möglich? | Voraussetzung | Recovery | DFU |
|-----|----------|---------------|----------|-----|
| UVDM Access legitim | Nein | Apple-Client + Ent | — | — |
| UVDM Infra (Kext/Lib) | Ja | USB-C HomePod | Forschung | — |
| EnterRecovery / AMP Restore | Ja | usbmux BootedOS | **ja** | nein |
| PutIntoDFU | Wirkung nein | MRE+SWD | nein | Ziel unerreichbar |
| UVDM Mode/Reset als Recovery | Nein | — | nein | nein |
| Entitlement-Bypass | Out of scope | — | — | — |

---

## Was wir am System gesehen haben

- **Mac16,12**, macOS **26.2**, Full Security, SIP on  
- UVDM-Kexts geladen; Endpoint **IECS Protocol ID 4**  
- Cryptex `os.dmg`/`app.dmg`: kein UVDM-Client  
- SystemRecovery: nur Tickets, kein Root-Scan  
- Configurator/AMP: Restore über MobileDevice, **0** UVDM-Ent  
- HomePod IPSW KC: ENT-String = Gate; Userspace-Holder nicht gefunden
