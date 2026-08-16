# Drittanbieter-Referenzen

Dieses Verzeichnis enthält keinen fremden Quellbaum. Externe Werkzeuge werden aus ihren Originalquellen bezogen. Unsere Änderungen liegen ausschließlich als Diff unter `patches/`.

## macvdmtool

- **Originalprojekt:** Asahi Linux
- **Quelle:** https://github.com/AsahiLinux/macvdmtool
- **verwendeter Basis-Commit:** `b22ae51eb43a0e1daa21d41616ac899f28e7bf8a`
- **Zweck:** Apple-VDM-Kommunikation über AppleHPM/DBMa untersuchen.
- **verwendete Funktion:** VDM senden, Action List/Info/Perform und Antworten auswerten.
- **beobachtetes Ergebnis:** `0x10`/`0x11` konnten gelesen werden; `0x0106` und `0x0606` wurden in dokumentierten Läufen bestätigt, ohne automatisch SecureROM-USB zu erzeugen.
- **eigene Änderungen:** `patches/macvdmtool-homepod-changes.patch`

Für diesen Schritt wurde macvdmtool verwendet. Das ursprüngliche Tool ist nicht Bestandteil dieses Verzeichnisses.

## usbliter8

- **Originalprojekt:** prdgmshift/usbliter8
- **Quelle:** https://github.com/prdgmshift/usbliter8
- **verwendeter Basis-Commit:** `afe8b5c8998fce63e76c0b2a88c606c61e2950c7`
- **Zweck:** USB-Host-/checkm8-Forschungsbasis für t8006 und RP2350.
- **verwendete Funktion:** PIO-USB-Host, USB-Control-Transfers und exploitnahe t8006-Pfade.
- **beobachtetes Ergebnis:** RP2350-PiZero-Port, Diagnostik und Timingänderungen wurden implementiert; PWND auf dem HomePod mini ist nicht bestätigt.
- **eigene Änderungen:** `patches/usbliter8-homepod-changes.patch`
- **eigener Zusatzcode:** `src/host_enum_probe/` (kein Upstream-Quellbaum)

## PongoOS

- **Originalprojekt:** palera1n/PongoOS
- **Quelle:** https://github.com/palera1n/PongoOS
- **verwendeter Branch:** `iOS15`
- **verwendeter Basis-Commit:** `e98323f8a09abd80fc4cbcd74dee023b91a1ec22`
- **Zweck:** Vorbereitung einer t8006/S5-Plattform für einen späteren Loader-/Kernelanalyse-Pfad.
- **verwendete Funktion:** frühe Plattforminitialisierung, USB, Shell und Treiberschicht.
- **beobachtetes Ergebnis:** t8006-Erkennung, Plattformdefinition und defensive Treiber-Skips wurden implementiert; laufendes PongoOS am HomePod mini ist nicht bestätigt.
- **eigene Änderungen:** `patches/pongoos-homepod-changes.patch`

## Tamarin-C

- **Originalprojekt:** stacksmashing/tamarin-c
- **Quelle:** https://github.com/stacksmashing/tamarin-c
- **verwendeter Basis-Commit:** `f8309af2d733e23cb9e7a154dad8322a8239ab00`
- **Zweck:** externe FUSB302-/RP2040-Plattform für Apple USB-C/PD/VDM untersuchen.
- **verwendete Funktion:** PD-/CC-Verhandlung, Apple-VDM-Actions und Pin-Mapping.
- **beobachtetes Ergebnis:** HomePod-spezifisches Info-Packing wurde implementiert; ein physischer vollständiger `0x1227`→PWND-Handoff ist nicht bestätigt.
- **eigene Änderungen:** `patches/tamarin-c-homepod-changes.patch`

## Raspberry Pi Pico SDK

- **Originalprojekt:** Raspberry Pi
- **Quelle:** https://github.com/raspberrypi/pico-sdk
- **verwendeter Commit:** `98a542c1a62fb549ffb5d66a3e5892b06276b670`
- **Zweck:** RP2040-/RP2350-Toolchain, Hardware-APIs, TinyUSB-Integration und UF2-Erzeugung.
- **verwendete Funktion:** GPIO, PIO, USB, Timing und Buildsystem.
- **beobachtetes Ergebnis:** eigene RP2350-Forschungs- und Diagnoseprogramme konnten gebaut werden.
- **Bestandteil dieses Verzeichnisses:** nein.

## Pico-PIO-USB

- **Originalprojekt:** sekigon-gonnoc/Pico-PIO-USB
- **Quelle:** https://github.com/sekigon-gonnoc/Pico-PIO-USB
- **verwendeter Commit:** `a5a2f5ae91988449ba576ec9d237e806d5cd4416`
- **Zweck:** USB-Host über RP2040/RP2350-PIO.
- **verwendete Funktion:** Low-Level USB-Host-/PIO-Transport.
- **beobachtetes Ergebnis:** Host-Enumeration und EP0-Diagnostik wurden auf der eigenen Plattform untersucht.
- **Bestandteil dieses Verzeichnisses:** nein.

## libirecovery / irecovery

- **Originalprojekt:** libimobiledevice/libirecovery
- **Quelle:** https://github.com/libimobiledevice/libirecovery
- **verwendete Version:** `1.3.1`
- **Zweck:** DFU-/Recovery-Geräte erkennen, Geräteinformationen lesen und offizielle Recovery-Komponenten übertragen.
- **verwendete Funktion:** `irecovery -q`, Dateiübertragung und Recovery-Kommandos.
- **beobachtetes Ergebnis:** Bootstufen, CPID/Board und DFU-/Recovery-Zustände wurden klassifiziert; iBSS/iBEC-/Restore-Experimente wurden durchgeführt.
- **Bestandteil dieses Verzeichnisses:** nein.

## libimobiledevice

- **Originalprojekt:** libimobiledevice
- **Quelle:** https://github.com/libimobiledevice/libimobiledevice
- **lokal beobachtete Toolversion:** `ideviceinfo 1.4.0`
- **Zweck:** BootedOS-/Lockdown-Geräteinformationen und Session-Beobachtung.
- **verwendete Funktion:** Geräteauflistung, Lockdown-Werte und BootedOS-Metadaten.
- **beobachtetes Ergebnis:** `AudioAccessory5,1`, B520AP und BootedOS-Verbindung wurden bestätigt.
- **Bestandteil dieses Verzeichnisses:** nein.

## pymobiledevice3

- **Originalprojekt:** doronz88/pymobiledevice3
- **Quelle:** https://github.com/doronz88/pymobiledevice3
- **verwendete Version:** `9.36.0` (aus archivierter lokaler `dist-info`-Metadatei wiederhergestellt)
- **Zweck:** TSS-/Restore-/IRecv-Abläufe und personalisierte Recovery-Komponenten.
- **verwendete Funktion:** IRecv, Restore-Objekte und TSS-bezogene Abläufe.
- **beobachtetes Ergebnis:** offizielle iBSS/iBEC-/Restore-Uploadketten konnten experimentell ausgeführt werden.
- **Bestandteil dieses Verzeichnisses:** nein.

## ipsw_parser

- **Originalprojekt:** NewRo1/ipsw_parser
- **Quelle:** https://github.com/NewRo1/ipsw_parser
- **verwendete Version:** `1.7.3` (Paketname `ipsw-parser`, aus archivierter lokaler `dist-info`-Metadatei wiederhergestellt)
- **Zweck:** BuildManifest-/IPSW-Strukturen lesen und Komponenten auswählen.
- **beobachtetes Ergebnis:** passende b520ap-Erase-Identities und Komponentpfade wurden ermittelt.
- **Bestandteil dieses Verzeichnisses:** nein.

## idevicerestore

- **Originalprojekt:** libimobiledevice/idevicerestore
- **Quelle:** https://github.com/libimobiledevice/idevicerestore
- **verwendete Version/Commit:** nicht abschließend festgehalten
- **Zweck:** offiziellen Restore-Ablauf und Komponentenreihenfolge vergleichen.
- **beobachtetes Ergebnis:** Hostreihenfolgen und Übergänge wurden als Referenz für eigene Experimente analysiert.
- **Bestandteil dieses Verzeichnisses:** nein.

## DarkSword-Analysis

- **Originalprojekt:** AntonioCiolino/DarkSword-Analysis
- **Quelle:** https://github.com/AntonioCiolino/DarkSword-Analysis
- **lokal untersuchter Commit:** `fd6b7b31a60f9309c1c5d7ded7052af75adc4a72`
- **Zweck:** Vergleich und Einordnung bestehender HomePod-/Bootforschung.
- **beobachtetes Ergebnis:** statische Vergleichspunkte; kein direkt übernommener Quellcode.
- **Bestandteil dieses Verzeichnisses:** nein.

## Apple-Systemwerkzeuge und private Frameworks

- **Quellen:** Bestandteil von macOS/Xcode; keine Weiterverteilung.
- **verwendet:** Finder, CoreDevice/devicectl, MobileDevice, AppleHPM-/AppleUVDM-Komponenten, `ioreg`, `system_profiler`, `otool`, `nm`, `codesign`.
- **Zweck:** USB-/Restore-/VDM-Verhalten und lokale Schnittstellen beobachten.
- **Ergebnis:** Messwerte, eigene Berichte und anonymisierte Ausgaben.
- **Bestandteil dieses Verzeichnisses:** keine Apple-Binaries, Frameworks oder Firmware.
