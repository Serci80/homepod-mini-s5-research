# Client Hunt Phase 3 — 2026-08-02

**Ziel:** Holder von `com.apple.private.AppleUVDMUserClient.access` + alternative UVDM-Pfade.

## Ergebnis in einem Satz

**Kein Userspace-Client** mit dem Entitlement auf diesem Mac; DSC-Count **0**. Einziger bekannter *in-kernel*-Konsument: `AppleUSBLightningAdapter` (Protocol ID **9** ≠ HomePod **4**).

## Suchen

| Methode | Treffer |
|---------|---------|
| `rg -a` Entitlement in `/System` `/usr` | nur Research-Docs + Kernel/KC — **kein** Mach-O-Client |
| DSC `dyld_shared_cache_arm64e` Entitlement-String | **0** |
| `rg -a AppleUVDM` PrivateFrameworks/Extensions | nur UVDM-Kexts/Plugin + CoreAnalytics-Config + LightningAdapter-Plist |
| codesign USB-Daemons (`usbctelemetryd`, `usbcupdater`, `usbpowerd`, …) | **kein** UVDM-Entitlement; teils gar keine Entitlements-Blob |
| Live `ioreg` | HomePod DataEP1 IECS ID **4** EP **76**; Adapter 2× DataEP |

## Legitime UVDM-Konsumenten (aktualisiert)

| Akteur | Ebene | Match | Entitlement? | HomePod? |
|--------|-------|-------|--------------|----------|
| `AppleUVDMLib.plugin` | Userspace API | CFPlugIn | Caller braucht UC-Entitlement | theoretisch, Open blockiert |
| `AppleUSBLightningAdapter.kext` | Kernel | Provider `AppleUVDMEndpoint`, **Protocol ID 9**, VID/PID 1452/5904 | n/a (in-kext) | **nein** (HomePod = Protocol ID **4**) |
| CoreAnalytics | Telemetrie | Event `…AppleUVDM.published` | n/a | nur Metadaten-Publish |
| `usbctelemetryd` / `usbcupdater` / `usbpowerd` | Daemon | keine UVDM-Strings/Ent | nein | ausgeschieden |

## HPM „DFU“-Strings (Mac `AppleHPM`)

Strings wie `Assuming forced DFU`, `ADFU`, `hpm-exit-dfu`, `terminating AUVDM` betreffen den **Host-USB-C/HPM-Controller** (Chip-Firmware/Mode), **nicht** HomePod-Geräte-DFU.

## Live-Bestätigung

```
HomePod @ Port1: Product=HomePod VID=1452 PID=30464 EP Length=44, DataEP1 IECS/4/76
Adapter @ Port2: 20W USB-C Power Adapter, EP Length=512, DataEP1+2
```

Open bleibt: uid=0 → `0xe00002c1`, uid=501 → `0xe00002c2`.

## Artefakte

Unter `artifacts/client_hunt_20260802/` (ioreg, daemon-ents, HPM-Strings, Lightning-Plist, …).

## Fazit / nächste sinnvolle Schritte

1. Userspace-Write-Pfad auf Consumer-macOS: **tot** ohne Apple-internal Client.  
2. Statisch weiter: Kernel-Dispatch/IECS auf HomePod-KC, Protocol-ID-4 vs. andere EPs.  
3. LightningAdapter-Disasm nur relevant für ID-9-Accessories, nicht HomePod.
