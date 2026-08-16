# Synthesis: Host vs on-device components for RTSP :7000 gate

**Run:** `20260715_221325_host_framework_airplay_usb`  
**Question:** Which components in the scanned **Mac host** paths plausibly gate `listen(:7000)` / AirTunes when the HomePod sees a USB host?

## Chain stages (from `docs/DECISION_CHAIN_RTSP_7000.md`)

| Stage | Role | Host evidence this run |
|-------|------|------------------------|
| **A** USB host enumeration | Trigger | Not in these binaries (IOKit/USB stack). `sharingd` has `ForceUSB`/`*NoUSB` only in **AirDrop** context — **irrelevant** to Pod RTSP. |
| **B** State variables (`HostAttached`, `TrustedHost`, …) | Correlate via lockdown | **No `HostAttached` string** in `sharingd`, `mediaremoted`, AirPlay*/CoreUtils* stubs, or arm64e shared-cache grep. Keys are **device lockdown domain**, not Mac AirPlay daemons. |
| **C** Policy / profile | Orange consumer, wired demo | **Not located** on host in searched paths. Mac `mediaremoted` `isUsingWiredEthernet` / `wired` describe **Mac routing**, not Pod policy. |
| **D** AirPlay / AirTunes stack | Browse/Resolve vs listener | Host **AirPlay* / CoreUtils*** frameworks are **empty stubs** (no extractable Mach-O). Mac has **no `airplayd`**. `mediaremoted` names **`airtunesd`** and **`AirTunes`** — likely XPC/client awareness of the **receiver daemon on Apple platforms**, but this Mac binary does **not** implement Pod port 7000. `sharingd`: `com.apple.airplay`, HomePod **handoff** — **client/UI**, not listener. |
| **E** `listen(:7000)` | RTSP absent under Mac-USB | **No host hit** for port 7000, RAOP registration, or RTSP listen in scoped binaries. Gate behavior matches **on-device** listener lifecycle (prior runs: closed on WiFi **and** NCM). |

## Irrelevant on HOST (for this gate)

- **`sharingd`** — Continuity/AirDrop/USB path strings, HomePod handoff, generic `AudioAccessory` model IDs; no RTSP/7000/HostAttached.
- **`mediaremoted` (Mac)** — Group session, route recommendation **suppress***, `homePodListener` for **Mac UI** joining Pod sessions; `suppress` ≠ closing Pod :7000.
- **AirPlayReceiver/Sender/Support/RoutePrediction*, CoreUtils*, MediaRemoteDaemonServices** — no runnable Mach-O in framework paths on this macOS build.
- **`disableAirPlay` in dyld cache** — `disableAirPlayMirroringDuringPlayback` (client playback), not HomePod USB policy.

## Hypothesized ON-DEVICE (not verifiable from host stubs; needs IPSW/rootfs or live device strings)

| Component | Hypothesis | Stage |
|-----------|------------|--------|
| **`airplayd`** | Owns or supervises AirTunes RTSP listener and registration; primary **E** suspect. | D → E |
| **`mediaserverd` / media stack** | May co-host or trigger AirPlay server bring-up. | D → E |
| **`mediaremoted` (audioOS)** | Parallels Mac daemon but on accessory; `listening mode` / route APIs may differ; **D** not **E** unless also binds 7000. | D |
| **`audioaccessoryd` / AudioAccessoryServices** | USB/host attach state machine, consumer throttle, profile — **B → C** (aligns with lockdown `HostAttached`). | B → C |
| **CoreUtils + AirPlayReceiver (device)** | Full frameworks (missing on Mac stubs); low-level AirPlay/RAOP listen. | D → E |
| **Lockdown / usbmuxd consumers on Pod** | Read `HostAttached` / `TrustedHostAttached`; feed policy — **B**, not host `sharingd`. | B |

## IPSW / rootfs status

- One **AudioAccessory5,1** restore IPSW on Desktop (~1.4 GB) appears **truncated** (unzip/python: no central directory) — **could not** string-scan `airplayd`/`mediaserverd` from firmware this run.
- No other extracted rootfs or device `airplayd` binary found under Desktop research folders.

## Top 20 strings (ranked for decision-chain relevance)

1. `isUsingWiredEthernet` — mediaremoted (Mac wired path; analog only)
2. `wired` — mediaremoted
3. `AirTunes` — mediaremoted
4. `airtunesd` — mediaremoted (names receiver daemon class)
5. `Error setting listening mode %@` — mediaremoted
6. `setListeningMode:outputDeviceUID:completion:` — mediaremoted
7. `initWithListeningMode:outputDeviceUID:` — mediaremoted
8. `_homePodListener` — mediaremoted (Mac-side Pod session listener)
9. `MRXPC_EXTERNAL_DEVICE_LISTENER_KEY` — mediaremoted
10. `[MRDPPFSQS] First MRD launch after boot, device is not an AudioAccessory` — mediaremoted (platform split)
11. `AudioAccessory` / `AudioAccessory5,1` / `AudioAccessory6,1` — sharingd + mediaremoted (model IDs, not gate)
12. `com.apple.airplay` — sharingd (prefs monitor)
13. `Current path is using a wired interface type` — sharingd (AirDrop path)
14. `ForceUSB` / `*NoUSB` — sharingd (AirDrop USB, not Pod)
15. `installAirPlayPreferencesMonitor` — sharingd
16. **(negative)** `HostAttached` — absent in host scope → device lockdown
17. **(negative)** `disableAirPlay` — only mirroring helper in cache
18. **(negative)** port `7000` / `RAOP` — absent in scoped host daemons
19. **(negative)** `/usr/libexec/airplayd` — missing on Mac
20. **(negative)** AirPlay*/CoreUtils* Mach-O — missing (stubs)

## Synthesis path (research direction)

```
Mac-USB attach
  → HostAttached (device lockdown)     [host binaries: no string — stay on Pod]
  → audioaccessoryd? / USB policy      [hypothesis B→C; needs device IPSW strings]
  → airplayd / AirTunes stack          [hypothesis D→E; airplayd not on Mac]
  → listen(:7000) OFF                  [proven behavior; implementation on device only]
```

**Conclusion:** This host string pass **does not** surface a Mac component that gates Pod RTSP :7000. Evidence pushes the decision chain **onto audioOS** (`airplayd`, accessory daemons, full AirPlay/CoreUtils), with `HostAttached` as a **device-reported state** already correlated in lockdown sweeps (separate runs), not encoded in Mac `sharingd`/`mediaremoted`.

**Next evidence (no unplug/recovery):** repair or re-download AudioAccessory IPSW; extract `airplayd`/`mediaserverd`/`audioaccessoryd`; strings for `HostAttached`, `7000`, `listen`, `suppress`, `wired`, `USB`.
