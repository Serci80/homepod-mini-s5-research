# Reproduktionskette: HomePod mini / S5 / t8006

Diese Anleitung verbindet die einzelnen Laborberichte zu einer durchgehenden, reproduzierbaren Versuchskette. Sie unterscheidet strikt zwischen bestätigten Zuständen, experimentellen Übergängen und noch nicht erreichten Zielen.

## Platzhalter

Private Werte werden nicht veröffentlicht:

```text
ECID:   <YOUR_ECID>
UDID:   <YOUR_UDID>
NONC:   <YOUR_APNONCE>
SNON:   <YOUR_SEPNONCE>
Serial: <YOUR_SERIAL>
```

CPID, BDID, VID/PID, Board, Chip, Firmware-Builds, Komponentennamen, Hashes, Protokollwerte, Timings und Fehlercodes bleiben technisch vollständig.

## Zustandsübersicht

| Stufe | USB | Erkennung | Ergebnis |
|---|---|---|---|
| BootedOS | `05AC:12B0` | MobileDevice/CoreDevice | bestätigt |
| Recovery | `05AC:1281` | irecovery/Finder | bestätigt |
| SecureROM DFU | `05AC:1227` | `MODE: DFU`, `SRTG: iBoot-3988.0.0.2.12` | bestätigt |
| iBSS | `05AC:1281` | Recovery ohne ROM-SRTG nach iBSS-DNLOAD | bestätigt |
| iBEC | `05AC:1281` | Upload + `go`, Reenumeration | starke Inferenz |
| RestoreOS | erwartet `05AC:12AC` | USB-Watch | in manueller Kette nicht erreicht |
| PWND/PongoOS | erwarteter PWND-String/Pongo-Konsole | usbliter8/Pongo | nicht bestätigt |

## 0. Gemeinsame Voraussetzungen

Hardware:

- HomePod mini, `AudioAccessory5,1`
- Board `b520ap`, S5/`t8006`, CPID `0x8006`, BDID `0x22`
- Apple-Silicon-Mac für MobileDevice, irecovery und AppleHPM/macvdmtool
- direktes, geeignetes USB-C-Kabel; für VDM kein gewöhnlicher Hub
- optional Waveshare RP2350-PiZero
- für getrennte USB2-/PD-Versuche eine Fixture, die CC/PD/VBUS und D+/D- kontrolliert trennt

Externe Tools, Commits und Buildschritte: `TOOL_BUILD_AND_PATCH_GUIDE.md` und `THIRD_PARTY.md`.

Vor jedem Lauf:

```bash
system_profiler SPUSBDataType
irecovery -q
idevice_id -l
```

Nur das für den jeweiligen Zustand passende Tool sollte gleichzeitig auf das USB-Gerät zugreifen. Parallele IRecv/libusb-Handles verursachten `Access denied` und `Pipe`-Fehler.

## 1. BootedOS-Baseline

Ausgang:

- HomePod normal gebootet
- erwartete USB-ID `05AC:12B0`
- MobileDevice-/Lockdown-Verbindung möglich

Erfolg:

- ProductType `AudioAccessory5,1`
- HardwareModel `B520AP`
- USB-PID `0x12B0`

Eigene Werkzeuge:

```bash
scripts/homepod_recovery_tools/capture_state_snapshot.sh
scripts/homepod_recovery_tools/service_state_probe.sh
```

Private UDID/Serienwerte in Ausgaben sind durch Platzhalter ersetzt. Technische Rohdaten liegen unter `measurements/` und `experiments/`.

Übergang: `AMDeviceEnterRecovery` bzw. Finder/Recovery-Pfad.

## 2. BootedOS zu Recovery

Ausgang: BootedOS `0x12B0`.

Eigene Implementierungen:

- `src/core/enter_recovery_once.c`
- `src/core/homepod_enter_recovery_runtime_test.sh`
- `scripts/homepod_recovery_tools/homepod_control_panel.sh`

Beobachtete Kette:

1. `AMDeviceConnect`
2. Pairing-/Session-Prüfung
3. `AMDeviceStartSession`
4. genau ein `AMDeviceEnterRecovery`
5. Session/Connection schließen
6. USB-PID unabhängig beobachten

Erwartet und beobachtet:

- API-Rückgabe `kAMDSuccess`
- später USB `05AC:1281`
- Finder zeigt Recovery

Wichtig: API-Erfolg und gesendeter Befehl sind noch kein Beleg des Zustandswechsels. Erfolgskriterium ist die spätere unabhängige USB-/Finder-Beobachtung.

Bekannter Fehlversuch: Recovery-Reboot/AutoBoot lieferte hostseitig Erfolg, blieb aber bei `0x1281`. Beleg: `RECOVERY_EXIT_RESULTS.md`, `NEGATIVE_RESULTS.md`.

## 3. Apple-VDM/DBMa

Ausgang:

- HomePod über direktes USB-C-Kabel am Apple-Silicon-Mac
- AppleHPM/AppleUVDM sichtbar
- DBMa erreichbar

Query-Reihenfolge:

```bash
sudo ./macvdmtool actions
sudo ./macvdmtool action-info 0x0606
sudo ./macvdmtool probe-actions
sudo ./macvdmtool perform --dry-run 0x0606
```

Protokoll:

- `0x05ac8010`: Get Action List
- `0x05ac8011`, Action-ID: Get Action Info
- `0x05ac8012`, gepacktes Payload: Perform Action
- Reply-Flags `0x40` ACK, `0x80` NAK, `0xc0` BUSY

Bestätigter `0x0606`-Lauf:

1. Liste enthält `0x0606`.
2. Action Info liefert `0x01820000`.
3. Packen: `(0x01820000 & 0xffff0000) | 0x0606 = 0x01820606`.
4. Senden: `{0x05ac8012, 0x01820606}`.
5. Antwortheader `0x05ac8052`, also ACK für Command `0x12`.
6. USB-Watch zeigt weiterhin kein `0x1227`, `0x1281`, `0x12AC` oder `0x12B0`.
7. Portzustand bleibt `TransportsActive=("CC")`.

Weitere Actions:

- `0x0106`: DFU/Hold, ACK beobachtet; keine automatische USB-Enumeration
- `0x4606`: Debug USB, NAK beobachtet
- `0x0306`: UART, experimenteller Info-Pack-Pfad

Erfolgskriterium dieses Schritts ist die korrekt klassifizierte VDM-Antwort. Ein ACK ist ausdrücklich kein Nachweis für SecureROM-DFU, PWND oder aktives USB2.

Logs: `experiments/artifacts/dfuusb_002/`, `REPORT_HOMEPOD_MACVDM_PROBE_001.md`, `REPORT_HOMEPOD_DFUUSB_002.md`.

## 4. SecureROM-DFU prüfen

Ausgang:

- USB `05AC:1227`
- `irecovery -q` meldet `MODE: DFU`
- SRTG `iBoot-3988.0.0.2.12`
- CPID `0x8006`, BDID `0x22`

```bash
irecovery -q
system_profiler SPUSBDataType
```

Private Werte:

```text
ECID: <YOUR_ECID>
NONC: <YOUR_APNONCE>
SNON: <YOUR_SEPNONCE>
```

Erfolgskriterium: PID und ROM-SRTG gemeinsam. `0x1227` ohne PWND-Tag ist normaler DFU, nicht exploitiert.

DFU-Surface:

- DNLOAD-Chunks `0x800`
- GETSTATE vor Upload: `dfuIDLE (2)`
- GETSTATUS nach Datenpaketen: `bStatus=0`, `bState=5`, PollTimeout 50 ms

## 5. SecureROM-DFU zu iBSS

Firmware:

- ProductType `AudioAccessory5,1`
- IPSW `AudioAccessory5,1_26.6_23L773_Restore.ipsw`
- Build `23L773`
- Erase BuildIdentity
- Komponente `Firmware/dfu/iBSS.b520.RELEASE.im4p`
- BuildString `iBoot-13822.120.5~2081`

Signing:

1. Aktuelle AP-/SEP-Nonce aus dem DFU-Gerät lesen.
2. Passende Erase-BuildIdentity für `b520ap` wählen.
3. TSS-Ticket für genau diese Nonce und Komponente anfordern.
4. `ApImg4Ticket` und iBSS-IM4P zu personalisiertem IMG4 zusammensetzen.
5. Private ECID/Nonces niemals aus einem anderen Gerät übernehmen.

Relevante TSS-/Manifest-Felder im verwendeten pymobiledevice3-9.36.0-Pfad:

```text
@ApImg4Ticket
ApECID
ApNonce
ApSepNonce            # wird im Request als SepNonce serialisiert
ApChipID
ApBoardID
ApSecurityDomain
ApProductionMode
ApSecurityMode
ApSupportsImg4
UniqueBuildID
Ap,OSLongVersion
BuildIdentity.Info.DeviceClass
BuildIdentity.Info.RestoreBehavior
Manifest.<component>.Info.Path
Manifest.<component>.Info.BuildString
Manifest.<component>.Digest
```

Die privaten Werte werden zur Laufzeit vom eigenen Gerät gelesen. Nur Feldnamen und Struktur sind hier veröffentlicht.

Beobachteter Transfer:

- personalisiertes iBSS: 1120886 Bytes
- 548 Pakete zu `0x800`
- erster DNLOAD bis ZLP: etwa 0,717 s
- USB-Reset nach Finish
- Reenumeration `0x1227 -> 0x1281` etwa 2,54 s nach Reset

Erfolg:

- `MODE: Recovery`
- PID `0x1281`
- ROM-SRTG nicht mehr vorhanden
- keine weitere Komponente gesendet

Details und Rohmetriken: `T8006_IBSS_HANDOFF_001.md`, `experiments/artifacts/t8006_ibss_handoff_001/`.

## 6. iBSS zu iBEC

Ausgang:

- Recovery `0x1281`
- iBSS als vorheriger kausaler Schritt
- kein ROM-SRTG

Firmware:

- `Firmware/dfu/iBEC.b520.RELEASE.im4p`
- Build `23L773`, Erase
- BuildString `iBoot-13822.120.5~2081`

Beobachtet:

- personalisiertes iBEC: 1120895 Bytes
- Init Control `0x41/0`
- Chunks `0x8000`
- 35 Pakete
- Upload etwa 0,032 s
- einmal `go`, `b_request=1`
- Buslücke etwa 2,09 s
- Reenumeration wieder als `0x1281`

Erfolgskriterium: kompletter Upload, `go`, Buslücke und Recovery-Reenumeration. Da iBSS und iBEC dieselbe USB-Identität zeigen können, ist „iBEC läuft“ eine starke Inferenz aus der kausalen Sequenz.

Details: `T8006_IBEC_HANDOFF_001.md`, `experiments/artifacts/t8006_ibec_handoff_001/`.

## 7. iBEC zu RestoreOS — durchgeführte Fehlversuche

Ausgang:

- laufendes iBEC, Recovery `0x1281`
- stabile aktuelle Nonce
- frisches TSS-Ticket nach dem letzten iBEC-/Nonce-Refresh

Kanonische Reihenfolge:

```text
setenv auto-boot false
saveenv
ACIBT              -> firmware
ACIWIFI            -> firmware
ANE                -> firmware
AOP                -> firmware
GFX                -> firmware
RestoreRTP         -> firmware
RestoreTrustCache  -> firmware
SIO                -> firmware
RestoreRamDisk     -> ramdisk
wait ~8 s
RestoreDeviceTree  -> devicetree
RestoreSEP         -> rsepfirmware
RestoreKernelCache -> bulk upload
setenv boot-args rd=md0 nand-enable-reformat=1 -progress
bootx
```

Attempt 11 bestätigt für jeden Datei-/Command-Schritt `rc=0`; Upload-Zeitstempel und Reihenfolge stehen vollständig in `experiments/artifacts/t8006_restoreos_boot_001/attempt11_20260812_212924/upload_order.json`.

Erwartet:

- `0x1281 -> none -> 0x12AC`
- danach sofort stoppen, keine ASR-/Ramrod-Session

Beobachtet:

- keine Buslücke
- PID blieb `0x1281`
- `first_12ac = null`
- kein ASR/Ramrod

Bekannte Fehlversuche:

- TSS vor iBEC-Nonce-Refresh: Verify/Pipe
- parallele bzw. neu gebundene IRecv-Handles: Access denied
- DeviceTree-Pipe
- Kernel und `bootx` über verschiedene Handles
- `irecovery -c bootx` und separates `b_request=1`: beide ohne `0x12AC`

Alle Attempts und Rohfehler liegen unter `experiments/artifacts/t8006_restoreos_boot_001/`.

## 8. RP2350 USB-Host

Pinout:

```text
Native USB-C J2 -> Mac, Power, CDC/UF2
GP6  -> HomePod D+
GP7  -> HomePod D-
GND  -> gemeinsame Masse
PIO-VBUS -> nicht mit HomePod-VBUS verbinden
PIO-CC   -> nicht als HomePod-CC verwenden
HomePod VBUS/CC -> externe PD-/Rp-Source-Fixture
```

Das PiZero-J4 hat bereits etwa 27-Ohm-Serienwiderstände, aber CC-Rd und ist kein vollständiger HomePod-Host-Port.

`host_enum_probe`:

1. UF2 flashen.
2. CDC-Banner prüfen.
3. Ohne Device `alive` alle etwa zwei Sekunden.
4. Erst mit korrekter Fixture D+/D-/GND verbinden.
5. Erfolg: Attach, Reset, Device Descriptor, `SET_ADDRESS`, VID/PID.

Details: `HOST_ENUM_PROBE_001.md`, `PIZERO_USB_HOST_WIRING_001.md`, `H-BOOT-012_USB_C_DATA_INJECTOR.md`.

## 9. usbliter8/Pongo-Übergang

Geplanter, nicht bestätigter Pfad:

```text
SecureROM DFU 0x1227
-> usbliter8 t8006/checkm8
-> PWND im iBoot-Serial
-> Pongo.bin laden
-> Pongo-Konsole
```

Der RP2350-Port, t8006-Patches und PongoOS-Plattformcode sind vorhanden. Nicht bestätigt:

- stabiler physischer RP2350-Attach am HomePod
- PWND
- PongoOS-Ausführung
- audioOS-Kernelpatch/Boot

Erfolg darf erst gemeldet werden, wenn der PWND-String bzw. eine Pongo-Konsole direkt beobachtet wurde.

## 10. Datenablage

- `docs/`: interpretierte Berichte und Anleitungen
- `scripts/`, `src/`: eigene Programme
- `patches/`: Änderungen gegen gepinnte Upstreams
- `experiments/artifacts/`: vollständige textuelle Attempt-/Analyseartefakte
- `experiments/evidence_full/`: anonymisierte technische Evidence
- `measurements/`: Rohlogs, USB-Watches, Timings und Terminalausgaben
- `firmware/COMPONENT_IDENTIFICATION.md`: Komponentenkatalog ohne Firmware-Binaries

Technische Logs bleiben vollständig. Nur private Felder und echte Secrets sind durch Platzhalter ersetzt.
