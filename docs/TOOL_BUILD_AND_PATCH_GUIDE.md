# Externe Tools reproduzierbar beziehen, patchen und bauen

Dieses Repository enthält keinen fremden Source-Tree. Die folgenden Befehle beziehen die Upstreams an den im Labor verwendeten Basis-Commits und wenden ausschließlich unsere Änderungen aus `patches/` an.

Alle Pfade sind Beispiele. `<PUBLIC_REPO>` bezeichnet dieses Repository, `<WORK>` ein lokales Arbeitsverzeichnis.

## 1. macvdmtool

Upstream: `https://github.com/AsahiLinux/macvdmtool.git`  
Basis: `b22ae51eb43a0e1daa21d41616ac899f28e7bf8a`

```bash
git clone https://github.com/AsahiLinux/macvdmtool.git <WORK>/macvdmtool
cd <WORK>/macvdmtool
git checkout b22ae51eb43a0e1daa21d41616ac899f28e7bf8a
git apply <PUBLIC_REPO>/patches/macvdmtool-homepod-changes.patch
make
```

Voraussetzung: macOS auf Apple Silicon, Xcode Command Line Tools. Die Ausführung benötigt Root-Rechte.

Query-only:

```bash
sudo ./macvdmtool actions
sudo ./macvdmtool action-info 0x0606
sudo ./macvdmtool probe-actions
sudo ./macvdmtool perform --dry-run 0x0606
```

Perform genau einmal:

```bash
sudo ./macvdmtool dfu       # Action 0x0106
sudo ./macvdmtool dfuusb    # gated 0x10 -> 0x11 -> packed 0x12/0x0606
sudo ./macvdmtool perform 0x4606
```

`dfuusb` ermittelt zuerst Action List und Action Info. Für den beobachteten HomePod-Lauf war Info `0x01820000`; daraus entstand `(info & 0xffff0000) | 0x0606 = 0x01820606`. ACK bestätigt nur die Annahme der Action, nicht SecureROM-DFU oder USB2-Aktivierung.

Belege: `REPORT_HOMEPOD_MACVDM_PROBE_001.md`, `REPORT_HOMEPOD_DFUUSB_002.md`, `experiments/artifacts/dfuusb_002/`.

## 2. usbliter8 / RP2350-PiZero

Upstream: `https://github.com/prdgmshift/usbliter8.git`  
Basis: `afe8b5c8998fce63e76c0b2a88c606c61e2950c7`

```bash
git clone https://github.com/prdgmshift/usbliter8.git <WORK>/usbliter8
cd <WORK>/usbliter8
git checkout afe8b5c8998fce63e76c0b2a88c606c61e2950c7
git apply <PUBLIC_REPO>/patches/usbliter8-homepod-changes.patch
git clone https://github.com/raspberrypi/pico-sdk.git pico-sdk
git -C pico-sdk checkout 98a542c1a62fb549ffb5d66a3e5892b06276b670
git -C pico-sdk submodule update --init --recursive
export PICO_SDK_PATH="$PWD/pico-sdk"
cmake -S . -B build_rp2350_pizero \
  -DPICO_BOARD=waveshare_rp2350_pizero \
  -DPICO_SDK_PATH="$PICO_SDK_PATH"
cmake --build build_rp2350_pizero -j8
```

Erwartete Ausgabe: `build_rp2350_pizero/usbliter8.uf2`.

Verwendetes Boardprofil:

- Waveshare RP2350-PiZero, RP2350B, 16 MiB Flash
- PIO USB D+ = GP6
- PIO USB D- = GP7
- kein WS2812-Profil des RP2350-Zero

Das historische Labor-Artefakt hatte 109568 Bytes und SHA-256 `80303e1181f1235406432fd226254cc59f79a588b1137cc3080409e5236ac7b5`. Das Binary ist nicht enthalten; der Hash dient nur zur Identifikation.

## 3. Eigenes `host_enum_probe`

Der eigene Source liegt unter `src/host_enum_probe/`. Er benötigt den gepatchten usbliter8-Tree, Pico SDK und Pico-PIO-USB.

```bash
cd <WORK>/usbliter8
cmake -S host_enum_probe -B build_host_enum_probe \
  -DPICO_BOARD=waveshare_rp2350_pizero \
  -DPICO_SDK_PATH="$PICO_SDK_PATH"
cmake --build build_host_enum_probe -j8
```

Historisches UF2 v0.2:

- Name: `host_enum_probe.uf2`
- Größe: 98304 Bytes
- SHA-256: `63087ff8f7d59ae49c8529b3b0a79ea2bd61b272809d59ab2a35d8720afde652`

Erwartung ohne Device: Banner, `DP=GP6 DM=GP7`, `waiting for device...`, danach `alive` etwa alle zwei Sekunden.

## 4. Tamarin-C HomePod-Patch

Upstream: `https://github.com/stacksmashing/tamarin-c.git`  
Basis: `f8309af2d733e23cb9e7a154dad8322a8239ab00`

```bash
git clone https://github.com/stacksmashing/tamarin-c.git <WORK>/tamarin-c
cd <WORK>/tamarin-c
git checkout f8309af2d733e23cb9e7a154dad8322a8239ab00
git apply <PUBLIC_REPO>/patches/tamarin-c-homepod-changes.patch
export PICO_SDK_PATH=<WORK>/pico-sdk
cmake -S . -B build -DPICO_SDK_PATH="$PICO_SDK_PATH"
cmake --build build -j8
```

Historisches Build-Artefakt: `tamarin_c.uf2`, SHA-256 `a7f0d7b89eca4a7a05aedb9a43534e43bc9edfe98e403b771de733cd23a352d4`. Nicht enthalten.

Menü:

- `F`: Action List, query-only
- `D`: `0x0106` DFU/Hold
- `H`: `0x0606` mit HomePod-Info-Packing
- `I`: Upstream-iPhone-Legacy-Pfad
- `G`: `0x4606` Debug USB
- `S`: `0x0306` UART

Stock-Tamarin-C bietet 5 V. Ein sauberer HomePod-Boot kann 9-V-PD benötigen. Diese Softwareänderung ersetzt keine geeignete PD-/CC-/VBUS-Hardware.

## 5. PongoOS t8006-Vorbereitung

Upstream: `https://github.com/palera1n/PongoOS.git`  
Branch/Basis: `iOS15`, `e98323f8a09abd80fc4cbcd74dee023b91a1ec22`

```bash
git clone https://github.com/palera1n/PongoOS.git <WORK>/PongoOS
cd <WORK>/PongoOS
git checkout e98323f8a09abd80fc4cbcd74dee023b91a1ec22
git submodule update --init --recursive
git apply <PUBLIC_REPO>/patches/pongoos-homepod-changes.patch
make all
```

Erwartete Upstream-Buildprodukte: `build/Pongo`, `build/Pongo.bin`, `build/checkra1n-kpf-pongo`, `build/PongoConsolidated.bin`.

Die t8006-Plattformänderungen sind gebaut bzw. statisch vorbereitet, aber auf dem HomePod mini nicht als laufendes PongoOS bestätigt. `PWND` und Pongo-Ausführung bleiben `UNKNOWN`.

## 6. Restore-Tools

Verwendet:

- libirecovery / `irecovery` 1.3.1
- libimobiledevice / `ideviceinfo` 1.4.0
- pymobiledevice3 9.36.0
- ipsw-parser 1.7.3

Die eigenen Orchestrierungsprogramme liegen unter `scripts/homepod_recovery_tools/`. Abhängigkeiten müssen aus den in `THIRD_PARTY.md` genannten Originalquellen installiert werden.

## Patch-Prüfung

Vor dem Build:

```bash
git status --short
git diff --check
git apply --check <PUBLIC_REPO>/patches/<patch-name>.patch
```

Nach Anwendung sollte der Working Tree ausschließlich die im Patch beschriebenen Änderungen zeigen. Kein in diesem Repository dokumentierter Hash ersetzt eine eigene Integritäts- und Herkunftsprüfung.
