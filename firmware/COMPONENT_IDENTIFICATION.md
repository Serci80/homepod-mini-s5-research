# Firmware-Komponenten eindeutig identifizieren

Keine der folgenden Dateien ist in diesem Repository enthalten. Die Angaben identifizieren die im Labor verwendeten Komponenten und die lokal erzeugten, personalisierten IMG4-Ausgaben.

## Firmware-Basis

| Feld | Wert |
|---|---|
| ProductType | `AudioAccessory5,1` |
| Board / DeviceClass | `b520ap` |
| Chip | Apple S5 / `t8006` |
| CPID | `0x8006` |
| BDID | `0x22` |
| Firmware | 26.6 |
| Build | `23L773` |
| IPSW-Name | `AudioAccessory5,1_26.6_23L773_Restore.ipsw` |
| BuildIdentity | Customer Erase Install / `RestoreBehavior=Erase` |
| iBoot BuildString | `iBoot-13822.120.5~2081` |

## DFU-Komponenten

| Manifest-Key | IPSW-Pfad | Rolle | Personalisiert |
|---|---|---|---|
| iBSS | `Firmware/dfu/iBSS.b520.RELEASE.im4p` | SecureROM-DFU zu iBSS-Recovery | ja |
| iBEC | `Firmware/dfu/iBEC.b520.RELEASE.im4p` | iBSS zu iBEC-Recovery | ja |

Beobachtete personalisierte Größen:

- iBSS: 1120886 Bytes
- iBEC: 1120895 Bytes
- `ApImg4Ticket`: 6511 Bytes

Ein SHA-256 dieser beiden temporären Dateien wurde im historischen Lauf nicht separat archiviert. Größe, BuildIdentity, IM4P-Pfad, IMG4-Header und Ticketkontext sind erhalten. Neu erzeugte Dateien sind nonce-/ticketgebunden und müssen deshalb pro Gerät selbst gehasht werden.

## Restore-Komponenten

Bekannte Pfade:

| Manifest-Key | IPSW-Pfad | iBoot-Kommando |
|---|---|---|
| RestoreRamDisk | `094-97887-085.dmg` | `ramdisk` |
| RestoreTrustCache | `094-97887-085.dmg.trustcache` | `firmware` |
| RestoreDeviceTree | `Firmware/all_flash/DeviceTree.b520ap.im4p` | `devicetree` |
| RestoreSEP | `sep-firmware.b520.RELEASE.im4p` | `rsepfirmware` |
| RestoreKernelCache | `kernelcache.release.b520` | Bulk, danach `bootx` |

Weitere `IsLoadedByiBoot`-Keys und IPSW-Pfade aus der Erase-BuildIdentity
(`Customer Erase Install (IPSW)`, Chip `0x8006`, Board `0x22`, Build `23L773`):

| Manifest-Key | IPSW-Pfad |
|---|---|
| ACIBT | `Firmware/ACIBTFirmware/BT_FW_m9.im4p` |
| ACIWIFI | `Firmware/aciwififirmware/wifi_armv7r_m9_rtkit_image.im4p` |
| ANE | `Firmware/ane/h11_ane_fw_mercury.im4p` |
| AOP | `Firmware/AOP/aopfw-b520aop.RELEASE.im4p` |
| GFX | `Firmware/agx/armfw_g11m.im4p` |
| SIO | `Firmware/SmartIOFirmware_ASCv2.im4p` |
| RestoreRTP | `Firmware/rtpfw.im4p` |
| RestoreTrustCache | `Firmware/094-97887-085.dmg.trustcache` |

Maschinenlesbare Quelle ohne Firmware-Binaries:
[`firmware/BuildManifest_26.6_metadata_projection.json`](BuildManifest_26.6_metadata_projection.json)
(Digests, `Info.Path`, `IsLoadedByiBoot`, `Personalize`, `EPRO`/`ESEC` für Erase-/Update-/Recovery-Identities).

## Hashes des Attempt-11-Laufs

Die Hashes beziehen sich auf lokal personalisierte IMG4-Komponenten des dokumentierten Laufes. Sie sind Identifikatoren des Laborartefakts, nicht universelle Firmware-Hashes und wegen ECID/Nonce/Ticket nicht zwingend auf einem anderen Gerät reproduzierbar.

| Komponente | Bytes | SHA-256 |
|---|---:|---|
| ACIBT | 2071315 | `d51eae7b3f995087c70bbf255ed1545f730901aac8a94fed964a431fc60645a2` |
| ACIWIFI | 2465475 | `64b47f220a02610c0c2fe34f87e8ea9a84924f8cfaca01fec2d67fdbd3778752` |
| ANE | 1759639 | `ee0030acd861083b0fe73ae4f66d2e80d1d2d8776da8b2fb6af488830d55a7ab` |
| AOP | 1079703 | `65d583d747bf81e210740f193240c848ec14ad2bfb9dedcef5d2133ffcc9dfbe` |
| GFX | 1158799 | `3963859ed8c784abba1c2497713527e23f7e88f6e19ea810d31e914d1ab9d64d` |
| RestoreRTP | 901357 | `a49472c2c1558cfcdf8a5ea2cdc2909718bca82c55e3a71d67a2425ee08e47cb` |
| RestoreTrustCache | 13084 | `a29651bc8bf9c0a46c941788ffea61f0aeb7d1c4be2d9062a6dc7d24d7584ced` |
| SIO | 1159371 | `7b0c271918dc44867216e312089b72ca9adc0402e6777bfb0976b63691d50cf7` |
| RestoreRamDisk | 121641370 | `80e9aea68b169665b3f1a64b3f3954836a03dcf94a4e65622a87c95550886992` |
| RestoreDeviceTree | 28406 | `46c70d43beca8c1db4607af215845679b24767b9f7894ee05a2f15e927a21165` |
| RestoreSEP | 3398272 | `98fa6f0cdc2f29a3ebfff531cc83a3a8063afc885172016d680888bb1f605f7b` |
| RestoreKernelCache | 16970452 | `1d3644a0af74fb8a8cd5fe0f5186fa0fb15a69ae42ee66c7ea7c5c4df7ff5ffc` |

Maschinenlesbare Quelle: `experiments/artifacts/t8006_restoreos_boot_001/attempt11_20260812_212924/component_stats.json`.

## Signing-/Nonce-Zusammenhang

1. ECID, APNonce und SEPNonce werden vom eigenen Zielgerät gelesen.
2. BuildIdentity und Komponentendigest stammen aus dem selbst bezogenen IPSW.
3. TSS liefert ein `ApImg4Ticket` für diese Kombination.
4. IM4P und Ticket werden zu einem personalisierten IMG4 verbunden.
5. Ein iBEC-Refresh kann NONC ändern. Danach muss das Ticket neu angefordert werden.
6. Ein Ticket oder personalisiertes IMG4 eines anderen Geräts darf nicht übernommen werden.

Veröffentlichte Platzhalter:

```text
ECID=<YOUR_ECID>
NONC=<YOUR_APNONCE>
SNON=<YOUR_SEPNONCE>
```

## Reproduktionsprüfung

Nach lokaler Personalisierung:

```bash
shasum -a 256 <component>.personalized.img4
file <component>.personalized.img4
```

Erwartet:

- ASN.1/IMG4-Container
- enthaltenes IM4P
- Komponentengröße plausibel zum Katalog
- Ticket für aktuelle Nonce

Die Binary selbst, das IPSW und TSS-Tickets bleiben außerhalb dieses Repositories.
