# H-IPSW-1o — Mac-USB → Writer-Kante (`setEnabled:` / HomePod-Äquivalent)

**Stand:** 2026-07-16  
**Basis:** DSC 23L471 AudioAccessory5,1 · `xref_1o_usb_setEnabled/`  
**Scope:** nur die fehlende Kante Writer ← ? ← Mac-USB/NCM/HostAttached. Keine allgemeine AirPlay-Analyse.

---

## Trennung (Auftrag)

| Kante | Status |
|-------|--------|
| ✔ Writer belegt | `-[SBSoundBoard enableAirPlay:]` schreibt Suite `com.apple.airplay` / Key `"enabled"` + `notify_post(com.apple.airplay.prefsChanged)`. Parallel tvOS-API: `-[PBSAirPlaySettings setEnabled:]` (gleiche Prefs + Notify). |
| ✔ PrefsChanged-Kette belegt | → APSSettings/`IsAirPlayEnabled` → `__StopServers` (1l–1n). |
| ❓ Mac-USB-Auslöser | **Kein** Code-Pfad HostAttached/NCM/Lockdown → Writer. Nächster vermittelnder Pfad identifiziert: **Power/SMC**, nicht USB-Host-State. |

---

## 1. `-[PBSAirPlaySettings setEnabled:]` — Caller / IPC

| Prüfung | Ergebnis |
|---------|----------|
| Externe `OBJC_CLASS_$_PBSAirPlaySettings`-Binds | ❌ nur PineBoardServices selbst |
| Direkte BL-Caller zur IMP | ❌ keine außerhalb PBS |
| MC `profileConnectionDidReceiveEffectiveSettingsChangedNotification:` | nur `_updateSettings` (**READ**) ≠ `setEnabled:` |
| XPC-String `com.apple.appletv.pbs.airplay-service-access` | existiert; **kein** USB/NCM/HostAttached-Client belegt |
| NSNotification / Darwin / Distributed / CFMessagePort / MIG | **kein** Treffer HostAttached→PBS |

**Verdict:** Auf diesem HomePod-IPSW ist PBS `setEnabled:` **kein** erreichbarer Mac-USB-Hebel. HomePod-nativer Writer ist SoundBoard.

---

## 2. HomePod-Writer-Kette (belegt)

```
HPAInsufficientPower / HPAThermalTrap / HPASiriSparkleMagic / Setup
        │
        ▼
HPActivityManager activity:requestsSubsystem:enabled:   (Subsystem 1 = "AirPlay")
        │
        ▼
-[SBSoundBoard activityManager:requestsSubsystem:enabled:]  (case sub==1)
        │
        ▼
-[SBSoundBoard enableAirPlay:]
        │
        ▼
NSUserDefaults suite com.apple.airplay  ·  key "enabled"
+ notify_post(com.apple.airplay.prefsChanged)
```

Subsystem-Tabelle: 1=AirPlay, 2=Manual Siri, 3=Media Playback, 4=Power, 5=Wifi.

Weitere `enableAirPlay:`-Caller: Setup-Success / `launchSetupIfNeeded` (nicht USB).

**HomePodSettingsDaemon:** Suite `com.apple.airplay` für P2P/Privilege/Password + `prefsChanged` — **kein** Master-`"enabled"`-Writer wie SoundBoard.

---

## 3. Vermittelnder Pfad zum Writer (Power — nicht HostAttached)

### 3.1 Trigger → Writer

```
+[SBUtils(InsufficientPower) insufficientPowerToBoot]
        │  (HomePod mini: hasInternalPowerAdapter = !isHomePodMini → FALSE → SMC-Pfad)
        ▼
AppleSMC  IOService  ·  Key FourCC 'ACSt' (0x41435374)
        │  ok-to-boot ⇔ (smc_out & 0x4) != 0
        │  bit2 clear → insufficientPower = YES
        ▼
Timer SBDispatchTimer (InsufficientPowerCheckCadence)
  → _checkInsufficientPower → _handleInsufficientPower:
  → applyInsufficientPowerState:YES
  → activity:… subsystem:1 enabled:NO   (= !state)
  → enableAirPlay:NO
```

Artefakte: `insuffToBoot_*.txt`, `insuff_timer_block.txt`, `HPAInsufficientPower_apply.txt`, `handleInsufficientPower.txt`.

### 3.2 Was das **nicht** ist

| Kandidat | Bezug zur Writer-Kante |
|----------|------------------------|
| `HostAttached` / `_kLockdownHostAttachedKey` | nur `liblockdown` (+ LLVM-Noise). **❌** kein String/Observer in SoundBoard → enableAirPlay |
| NCM / AppleUSBDeviceNCM LinkUp | **❌** keine Kante zu `enableAirPlay:` / PBS `setEnabled:` |
| `IOPSCopyExternalPowerAdapterDetails` / Watts | speist `currentPowerInput` → **Limiter** (`applyLimiter:`, cmp vs. 0x13=19W) — **❌≠** AirPlay-Enabled-Flip |
| XPC PBS AirPlay-Service | **❌** kein USB-Produzent belegt |

### 3.3 Einordnung Mac-USB

| Label | Aussage |
|-------|---------|
| **BEWIESEN** | Einziger belegter Policy→Writer-Pfad für `"enabled"` unter Power-Stress: **SMC `ACSt` → HPAInsufficientPower → Subsystem 1**. |
| **BEWIESEN** | Mac-USB-Statevariablen HostAttached/NCM haben **keinen** Code-Edge zum Writer. |
| **WAHRSCHEINLICH** | Kaltboot-an-Mac / Sink≈500 mA kann `ACSt` flippen und so Prefs killen (passt zu HW-009). |
| **❓ / gegen Absolute** | Live G5: HostAttached=true mit Resolve OK → Prefs-`"enabled"` oft **noch an**; RTSP:7000 kann trotzdem zu sein → Mac-USB-Gate dann **≠** dieser Writer (anderer Hebel: stopServer/Platform — 1n). |

---

## 4. Abgebrochene Nebenpfade (kein Bezug zur Kante)

- Allgemeine AirPlay/RTSP/DirectLink-Analyse (1m) — abgebrochen.
- Watt-Limiter / 18W·20W-Constraints — nur Volume/UI, nicht Enabled-Writer.
- ThermalTrap / SiriSparkle — schreiben Subsystem 1, aber **kein** USB/NCM-Input.
- HPSD AirPlay-Access-Keys — spiegeln nicht Master-`enabled`.

---

## 5. Live-Test

| Item | Status |
|------|--------|
| `ideviceinfo` / `pymobiledevice3` / `idevicesyslog` | ❌ nicht installiert |
| USB-Enumeration HomePod | ⚠ in dieser Session kein AudioAccessory in `system_profiler` |
| Empirischer ACSt/InsufficientPower-Flip unter Mac-USB | ❓ ausstehend (Log: `insufficientPower %d`, `AirPlay enabled:`) |

---

## Verdict

```
Mac-USB / NCM / HostAttached
        ✕  (kein Code-Pfad)
        │
        ······  Power/SMC 'ACSt'  ······   ← einziger belegter Vermittler zum Writer
        │
        ▼
HPAInsufficientPower.applyInsufficientPowerState:
        ▼
activity subsystem:1 enabled:0
        ▼
-[SBSoundBoard enableAirPlay:]     ✔ Writer (HomePod)
        ·
-[PBSAirPlaySettings setEnabled:]  ✔ Writer-API (tvOS) — auf diesem IPSW ohne USB-Caller
```

**FEHLT für die Mission „Mac-USB → RTSP zu“:** Beweis, dass Mac-Attach (bei Wandnetzteil) überhaupt `"enabled"` schreibt. Code sagt: **über HostAttached/NCM nein**; über InsufficientPower nur wenn SMC `ACSt` mitflippt. Sonst bleibt der Prefs-Writer-Pfad für Mac-USB **geschlossen** und die RTSP-Kante liegt woanders.
