# HOMEPOD_ACE_FIRMWARE_HUNT_001

**Ziel:** In öffentlichen HomePod-/audioOS-IPSWs nach Ace-/USB-C-Portcontroller-Firmware suchen und mit t8012-Ace2-Schema vergleichen.  
**Modus:** nur statisch — kein Live-VDM, kein Flash, kein Exploit.  
**Keine Aussage „vollständig rekonstruiert“.**

Labels: **FAKT** | **STARKE INFERENZ** | **HYPOTHESE** | **UNBEKANNT**

---

## Kurzurteil

**In den untersuchten AudioAccessory5,1-IPSWs steckt keine ladbare Ace-/CD321x-Firmware-Payload.**  
Es gibt **DeviceTree- und Kernel-Treiber-Belege**, dass der Portcontroller **`usbc,cd3217`** (Ace2-Familie) ist und der AP ihn über **AppleHPMARMI2C** + `SSPS`/`aUFC`… anspricht — die **Controller-FW selbst** liegt nicht als IPSW-`im4p`/`uarp` vor.

Artefakte: `artifacts/homepod_ace_firmware_hunt_001/`

---

## 1. IPSW-Inventar

| IPSW | Quelle | Größe | Integrität | Label |
|------|--------|-------|------------|-------|
| `AudioAccessory5,1_26.5_23L471_Restore.ipsw` | iTunes HomePod Updates | 4145489283 | unzip -t OK | FAKT |
| dieselbe (trunc.) | LunaPod_Export | ~1.5 GB | Central Directory kaputt | FAKT — **nicht** primär genutzt |
| `AudioAccessory5,1_26.6_23L773_Restore.ipsw` | iTunes | 4145629336 | OK | FAKT |

Vollständige Dateiliste: [`ipsw_inventory.csv`](../artifacts/homepod_ace_firmware_hunt_001/ipsw_inventory.csv) (26.5, 32 Payload-Dateien).

**Ace-Dateiname-Treffer in Zip-Pfaden:** **0** (26.5 und 26.6). **FAKT**

BuildManifest (beide Builds): Manifest-Keys ACIBT, ACIWIFI, ANE, AOP, DeviceTree, GFX, KernelCache, LLB, OS, RTP, Rose, SEP, SIO, iBSS, iBEC, iBoot, Ramdisks… — **kein** `USBPortController*`, **kein** Ace/UARP. Needle-Scan Ace/CD32/HPM/UVDM/ZACE in Plist-Strings: **0**. **FAKT**

---

## 2. String-/Pfad-Suche

| Suchraum | Ergebnis | Label |
|----------|----------|-------|
| Zip-Pfadnamen Ace/CD32/USBPort/uarp/ZACE | leer | FAKT |
| OS/Recovery-mtree (strings) | nur Rausch-Treffer (`Ace`/`hPm` in Binärentropy) — **keine** Firmware-Pfade | FAKT Negativ sinnvoller Paths |
| Kernelcache-Strings | `usbc,cd3217`, `AppleHPMARMI2C`, `SSPS`, `aUFC`/`sUFC`/`mUFC`/`pUFC`, AppleUVDM* | FAKT **Treiber**, nicht Ace-ROM-Image |
| DeviceTree decodiert | `hpm` / `compatible: "usbc,cd3217"` / `usbc-fw-personality: "HPM,24"` / `usbc-flash-update: 1` | FAKT |

Details: [`string_hits.txt`](../artifacts/homepod_ace_firmware_hunt_001/string_hits.txt), [`fourcc_hits.txt`](../artifacts/homepod_ace_firmware_hunt_001/fourcc_hits.txt).

---

## 3. Binäre Kandidaten

| Kandidat | Bewertung | Ace-FW? |
|----------|-----------|---------|
| `Firmware/dfu/iBSS\|iBEC.b520` | IM4P `ibss`/`ibec`, AP-Boot | **Nein** — FAKT |
| `DeviceTree.b520ap.im4p` | IM4P `dtre` | **Nein**; beschreibt HPM-Knoten — FAKT |
| `SmartIOFirmware_ASCv2.im4p` | IM4P `siof` | **Nein** — FAKT Typ |
| `rtpfw.im4p` | IM4P `rtpf` | **Nein** — FAKT Typ |
| BT/WiFi/AOP/ANE/AGX/Rose/SEP | andere Coprozessoren | **Nein** — FAKT Namen/Rollen |
| AEA OS-Volumes | verschlüsselt; mtree ohne Ace-Pfad | Ace-FW darin **nicht belegt** — UNBEKANNT Inhalt, STARKE INFERENZ „nicht als separates Ace-Image referenziert“ |

Cortex-M0-Vektortabelle / `ZACE2-…`-Identstring: in keinem IPSW-Payload gefunden. **FAKT** Negativ (Klartext).

CSV: [`candidate_firmwares.csv`](../artifacts/homepod_ace_firmware_hunt_001/candidate_firmwares.csv).

---

## 4. Vergleich t8012-Ace2-Schema

| Ace2-Merkmal (öffentlich) | In HomePod-IPSW-FW? | Wo sonst? |
|---------------------------|---------------------|-----------|
| `AppleVDM_0x10/11/12` in Ace-ROM | **nicht** als Image | UNBEKANNT (kein Dump) |
| 4CC `VDMs`/`Gaid`/`LOCK`/`DBMa` | nicht in Ace-FW-Datei | Host-Tool + AP-KC kennt **`SSPS`**, **`aUFC`…** — FAKT KC |
| `CD3217` / `ZACE*` Identstring | kein FW-String | DT+KC: **`usbc,cd3217`** — FAKT |
| Patch-Trampoline / ROM+Patch | kein Image zum Vergleich | — |
| BOOT/APP Mode-Strings | nicht in IPSW-Ace-FW | macvdmtool Status `APP` am **Host**-HPM — anderes Gerät |

**Zuordnung:** HomePod-Portcontroller ist **belastbar Ace2-Familie (CD3217)** per DeviceTree/KC — **FAKT**.  
**Firmware-Blob Ace2-ähnlich aus IPSW:** **nicht auffindbar** — **FAKT**.

---

## 5. HomePod-spezifische Evidenz (Gate)

| Kriterium | Erfüllt? |
|-----------|----------|
| BuildManifest für AudioAccessory5,1/b520ap referenziert Ace-FW | **Nein** |
| DeviceTree nennt Portcontroller | **Ja** — `usbc,cd3217` |
| Dateiname/Metadaten Portcontroller-FW | **Nein** |
| Restore lädt Ace-FW für Board | **Kein** Manifest-Pfad |

→ DT/KC belegen **Chipfamilie und AP-Treiber**, nicht „IPSW enthält Ace-Firmware“.

---

## 6. Wenn keine Firmware im IPSW liegt

| Erklärung | Label |
|-----------|-------|
| FW **ROM-intern** auf CD3217 (wie Mac Ace2 Dump) | STARKE INFERENZ |
| Updates über **`usbc-flash-update: 1`** / Personality `HPM,24` — Mechanismus nicht im IPSW-Manifest | FAKT Property; Update-Kanal **UNBEKANNT** |
| Host-**Port-DFU / Ace3 UARP** (`USBPortController1`) ist Mac-Port, nicht HomePod-IPSW | FAKT frühere PortDFU-Analyse |
| Separat personalisierte / nichtöffentliche Bundles | HYPOTHESE |
| Ace-FW nur in verschlüsseltem OS ohne eigenen Manifest-Eintrag | HYPOTHESE schwach (kein mtree-Pfad) |

**Evidenzlücke:** Kein HomePod-Ace-ROM/Flash-Dump; kein UARP in IPSW; Flash-Update-Pipeline unklar trotz DT-Flag.

---

## 7. Antworten auf die Missionsfragen

| Frage | Antwort |
|-------|---------|
| Gibt es HomePod-nahe Ace-/Portcontroller-Firmware öffentlich im IPSW? | **Nein** als Payload. **Ja** als Hardware-Beschreibung (`cd3217`). |
| Belastbare Kandidaten? | Nur DT+KC-Treiberbezug — **keine** FW-Binärkandidaten. |
| Strukturen = Ace2? | Chip-ID **cd3217** = Ace2-Linie — **FAKT** Namensgleichheit Asahi/t8012. Dispatcher-FW **nicht** vergleichbar ohne Image. |
| Ace1/Ace3/HomePod-Revision? | DT sagt cd3217 (nicht cd3215-only; KC matcht beide Compatibles). Ace3-UARP **fehlt**. |
| Wo endet Evidenz? | Beim fehlenden FW-Blob und unklarem Flash-Pfad trotz `usbc-flash-update`. |

---

## Deliverables-Index

| Datei | Inhalt |
|-------|--------|
| `artifacts/…/ipsw_inventory.csv` | alle IPSW-Dateien 26.5 |
| `artifacts/…/candidate_firmwares.csv` | Kandidatenbewertung |
| `artifacts/…/string_hits.txt` | KC + DT |
| `artifacts/…/fourcc_hits.txt` | SSPS/aUFC… |
| `artifacts/…/buildmanifest_links.md` | Manifest-Bezug |
| `artifacts/…/devicetree_links.md` | HPM-Knoten |
| `artifacts/…/ace2_comparison.md` | Schema-Vergleich |
| `artifacts/…/unknowns.md` | offene Punkte |
