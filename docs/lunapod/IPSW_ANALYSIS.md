# IPSW-Analyse — AudioAccessory5,1 (HomePod mini)

**Build:** audioOS / „Apple TVOS“ **26.5** (`23L471`)  
**Datei:** `AudioAccessory5,1_26.5_23L471_Restore.ipsw`  
**SHA1 (api.ipsw.me):** `41d5c0b9cee06eb7f78b3ad05542b35699397d89`  
**Größe:** 4 145 489 283 Bytes (ZIP)  
**Methode:** partielles ZIP (HTTP Range) — Verzeichnis + alle kleinen Metadaten/Plists; große DMGs/Kernel/`*.im4p` nur inventarisiert. **Kein** Blind-Scan von Binärdaten, **kein** Patch/Resign/Geräte-Transfer.

**Arbeitskopie Metadaten:** `exports/ipsw_AudioAccessory5,1_23L471/{meta,plists}/`

### Vertrauensstufen

| Kürzel | Bedeutung |
|--------|-----------|
| **M** | bestätigt durch Manifest (`BuildManifest` / `Restore.plist`) |
| **P** | bestätigt durch Dateipfad/Dateiname im IPSW |
| **S** | nur aus Strings/Keys in gelesenen Plists |
| **V** | Vermutung / Ableitung ohne direkten Beleg in dieser IPSW |

---

## 1. Kurzfazit

Die IPSW enthält **genau ein Board** (`b520ap` / `B520AP`, CPID `0x8006`, BDID `0x22`) und **drei Restore-Identities** (Erase, Upgrade, Recovery). Das normale OS liegt als **AEA-verschlüsseltes** APFS-Image vor; Recovery hat ein **eigenes, kleineres** AEA-Volume; Restore-Ramdisks sind separate **`.dmg`**-Dateien. DFU-Bootloader (`iBSS`/`iBEC`) liegen unter `Firmware/dfu/`. Die Literale **`ApNonce`/`SepNonce` kommen in den Manifesten nicht vor**; Personalization ist über `Personalize` + `RestoreRequestRules` (u. a. `ApInRomDFU`) belegt.

---

## 1b. Fehlende Übergänge und Kennungen (markiert)

Legende in Diagrammen: **`[OK]`** belegt · **`[?]`** fehlend/unbekannt · **`[~]`** nur indirekt/benannt, nicht als Kennung oder beobachteter Übergang.

### Zustandsgraph (Host + IPSW)

```
                    USB-PID 0x12b0          ProductTypeID 0x22008006
                    [OK] Trace/Wiki         [OK] Restore.plist DFU+Recovery
                           │                         │
                           ▼                         ▼
 ┌─────────────┐    [?] Übergang     ┌──────────┐  [?] USB-PID     ┌───────────┐
 │  BootedOS   │ ──────────────────► │   DFU    │ ───────────────► │ Recovery  │
 │  Normalbetrieb │  (wer schaltet?   │ iBSS/iBEC│  (welcher PID?   │ Mode      │
 │  AudioAccessory │   EnterRecovery? │ [OK] P/M │   0x128x? andere?)│ [OK] Name │
 └─────────────┘    Reboot-API?)     └──────────┘                  └─────┬─────┘
       │                  [?]                                          │
       │ BootedOS-Restore                                              │ [?] Übergang
       │ ohne DFU? [?]                                                 ▼
       │                                                        ┌────────────┐
       └──────────────────────────────[?]─────────────────────► │ RestoreMode│
                                                                │ + Ramdisk  │
                                                                └─────┬──────┘
                                                                      │
                         Erase / Upgrade / Recovery Customer    [OK] M
                                                                      ▼
                                                                OS .dmg.aea
```

### Fehlende Übergänge

| ID | Übergang | Was fehlt | Belegt ist nur | Stufe Lücke |
|----|----------|-----------|----------------|-------------|
| **T1** | BootedOS → DFU | Auslöser, ob HomePod überhaupt in DFU geht, welche API/UI | iBSS/iBEC-Dateien; Rule `ApInRomDFU`; Host kennt DFU-Typen | **?** |
| **T2** | BootedOS → Recovery | Ob Finder-Restore Recovery erzwingt ohne sichtbaren PID-Wechsel | Host-Strings `AMRecoveryModeDevice`; Identity „Recovery Customer Install“ | **?** |
| **T3** | DFU → Recovery | Sequenz iBSS→iBEC→Recovery auf diesem Board | Typischer Apple-Stack (**V**); keine HomePod-Messung | **?** |
| **T4** | Recovery → RestoreMode | Wann `AMRestoreModeDevice` / Ramdisk läuft | Manifest `RestoreRamDisk`; Host-State-Machine-Namen | **?** |
| **T5** | BootedOS → Restore (direkt) | Ob Erase/Upgrade ohne DFU-USB möglich | `AMBootedOSResolveSystemRestoreImageOptions` (**S** Host) | **?** |
| **T6** | Restore → BootedOS | Post-Restore-Reboot/Appearance | Host „Waiting for post-restore appearance“ (**S**); nicht beobachtet | **?** |
| **T7** | Erase-Identity ↔ Recovery-Identity | Wann Host `RecoveryVariant` statt Erase-OS wählt | Key `RecoveryVariant` → `Recovery Customer Install` (**M**) | **~** (Link da, Auswahlregel fehlt) |

### Fehlende / unklare Kennungen

| ID | Kennung | Status | Anmerkung |
|----|---------|--------|-----------|
| **K1** | USB-PID Normal | **`[OK]` `0x12b0`** | nicht in IPSW; Trace/Wiki |
| **K2** | USB-PID DFU (HomePod) | **`[?]`** | IPSW nur `0x22008006` (Chip∥Board), **kein** PID; Discovery lauscht generische `0x122x`/`0x128x` |
| **K3** | USB-PID Recovery (HomePod) | **`[?]`** | wie K2; Wiki `0x1280`–`0x1283` = iOS, nicht HomePod-belegt |
| **K4** | USB-PID RestoreMode | **`[?]`** | Apple-TV hat `0x12ac`; HomePod unbekannt |
| **K5** | ProductTypeID DFU/Recovery | **`[OK]` `0x22008006`** | Manifest; Mapping auf USB **offen** |
| **K6** | ApNonce | **`[?]`** | kein Literal in Plists; `ftap`/`rfta` ohne Path (**~**) |
| **K7** | SepNonce | **`[?]`** | kein Literal; SEP `Personalize=true` (**~**) |
| **K8** | ECID / UniqueChipID in IPSW | **`[?]`** | gerätespezifisch, nicht im Bundle |
| **K9** | LocationID / USB Serial ↔ UDID | **`[~]`** | Host/Trace, nicht IPSW |
| **K10** | `ProductName: Apple TVOS` vs audioOS | **`[~]`** | Marketing/Fork-Name unklar |
| **K11** | Ramdisk-Inhalts-ID | **`[?]`** | nur Dateinamen/`RestoreRamDisk`-Key |
| **K12** | AEA-Schlüssel / Personalization-Ticket-Felder | **`[?]`** | nicht in IPSW lesbar |

### Identity-Lücken (Komponenten fehlen in Recovery)

| Komponente | Erase/Upgrade | Recovery-Identity | Markierung |
|------------|---------------|-------------------|------------|
| LLB | ja | **fehlt** | **[?]** warum |
| iBoot | ja | **fehlt** | **[?]** |
| SEP / RestoreSEP | ja | **fehlt** | **[?]** |
| ANE, RTP, Rose, … | ja | teils fehlend | **[?]** Scope Recovery |
| iBSS / iBEC | ja | ja | **[OK]** |
| RestoreRamDisk | ja | ja (gleich Erase-DMG) | **[OK]** |
| OS volume | groß AEA | klein AEA | **[OK]** unterschieden |

### Kurz: was geschlossen vs. offen ist

| Geschlossen **[OK]** | Offen **[?]** |
|----------------------|---------------|
| ProductType, Board, CPID, BDID, Build | USB-PIDs für DFU/Recovery/RestoreMode am HomePod |
| Drei IPSW-Variants + Image-Pfade | Jeder physische/USB-Zustandsübergang |
| DFU-*Dateien* und `ApInRomDFU`-Rule | Ob/wie Gerät DFU erreicht |
| Personalize-Flags | ApNonce/SepNonce-Literale und Ticket-Payload |
| Normal-USB `0x12b0` (extern) | Korrelation `0x22008006` ↔ USB |

---

## 2. Extraktionsstrategie (Punkt 11)

1. ZIP-Central-Directory gelesen → vollständige Dateiliste (`meta/zip_listing.txt`)  
2. Extrahiert: alle `*.plist`, Trustcaches, `root_hash`  
3. **Nicht** entpackt: `*.dmg`, `*.dmg.aea`, `kernelcache.*`, große `*.im4p`, `*.mtree`, `ftab.bin`  
4. Kein kompletter Binär-String-Scan über Firmware-Blobs  

---

## 3. Geräte- und Build-Identität

| Feld | Wert | Stufe |
|------|------|-------|
| ProductType | `AudioAccessory5,1` | **M** (`SupportedProductTypes`) |
| ProductVersion | `26.5` | **M** / **S** (`SystemVersion`) |
| ProductBuildVersion | `23L471` | **M** / **S** |
| ProductName (SystemVersion) | `Apple TVOS` | **S** |
| RestoreLongVersion | `23.12.471.0.0,0` | **S** (`RestoreVersion.plist`) ≡ `Ap,OSLongVersion` **M** |
| BoardConfig | `b520ap` | **M** (`Restore.plist` DeviceMap) |
| Ap,Target | `B520AP` | **M** |
| Ap,TargetType | `b520` | **M** |
| DeviceClass (Identity) | `b520ap` | **M** |
| Platform | `t8006` | **M** |
| CPID / ChipID | `32774` (`0x8006`) | **M** |
| BDID / BoardID | `34` (`0x22`) | **M** |
| Ap,SDKPlatform | `appletvos` | **M** |
| DFU/Recovery ProductTypeID | `570458118` = `0x22008006` = `(BDID<<24)\|CPID` | **M** + **V** (Packing-Interpretation) |
| SDOM / SCEP | `1` / `0` | **M** |

---

## 4. Dateibaum (vollständig, 42 Einträge)

Größen = unkomprimiert im ZIP.

```
BuildManifest.plist                          191401
Restore.plist                                  1099
RestoreVersion.plist                            362
SystemVersion.plist                             491
kernelcache.release.b520                   16949681

094-55306-084.dmg.aea                     192937984   ← Recovery-OS-Volume
094-55401-084.dmg                         123731995   ← Upgrade RestoreRamDisk
094-55588-081.dmg.aea                    3690987520   ← Normal-OS-Volume
094-56310-084.dmg                         121634843   ← Erase/Recovery RestoreRamDisk

Firmware/
  094-55306-084.dmg.aea.{mtree,root_hash,trustcache}
  094-55401-084.dmg.trustcache
  094-55588-081.dmg.aea.{mtree,root_hash,trustcache}
  094-56310-084.dmg.trustcache
  ACIBTFirmware/BT_FW_m9.im4p
  AOP/aopfw-b520aop.RELEASE.im4p
  Rose/r1hp0/ftab.bin
  SmartIOFirmware_ASCv2.im4p
  aciwififirmware/wifi_armv7r_m9_rtkit_image.im4p
  agx/armfw_g11m.im4p
  all_flash/
    DeviceTree.b520ap.im4p
    LLB.b520.RELEASE.im4p
    iBoot.b520.RELEASE.im4p
    sep-firmware.b520.RELEASE.im4p
    sep-firmware.b520.RELEASE.im4p.plist
  ane/h11_ane_fw_mercury.im4p
  dfu/
    iBEC.b520.RELEASE.im4p
    iBSS.b520.RELEASE.im4p
  rtpfw.im4p
```

---

## 5. Inventar Manifeste / Plists

| Pfad | Inhalt | Stufe |
|------|--------|-------|
| `BuildManifest.plist` | Identities, Digests, Personalize, RestoreRequestRules | **M** |
| `Restore.plist` | DeviceMap, SupportedProductTypes, DFU/Recovery-IDs, FS-Typen | **M** |
| `SystemVersion.plist` | ProductName/Version/Build | **S** |
| `RestoreVersion.plist` | RestoreVersion / LongVersion | **S** |
| `Firmware/all_flash/sep-firmware.b520.RELEASE.im4p.plist` | Digests `rsep` / `sepi` | **S** |
| `*.trustcache` | Trust-Caches zu Volumes/Ramdisks | **P** + gelesen (klein) |
| `*.root_hash` | IM4P-Tag `isys` (Systemvolumen-Hash) | **S** (Header gelesen) |

---

## 6. BuildManifest-Identities ↔ Board / Modus

Alle drei Identities: **DeviceClass `b520ap`**, ProductType **`AudioAccessory5,1`**.

| # | Variant | RestoreBehavior | Ap,OSReleaseType | Rolle |
|---|---------|-----------------|------------------|-------|
| 0 | Customer Erase Install (IPSW) | Erase | — | Voll-Lösch-Restore |
| 1 | Customer Upgrade Install (IPSW) | Update | — | Update-Restore |
| 2 | Recovery Customer Install | Erase | **Darwin Recovery** | Recovery-OS installieren |

**M:** Identity 0 verweist per `Info.RecoveryVariant` → `Recovery Customer Install`.

### Kern-Zuordnung Images

| Komponente | Erase (0) | Upgrade (1) | Recovery (2) | Klasse | Verschlüsselung | Stufe |
|------------|-----------|-------------|--------------|--------|-----------------|-------|
| **OS** | `094-55588-081.dmg.aea` (~3,69 GiB) | gleich | `094-55306-084.dmg.aea` (~193 MiB) | Normal-OS vs Recovery-OS | AEA (**P**/Dateiname); FS=APFS (**M**) | **M** |
| **RestoreRamDisk** | `094-56310-084.dmg` | `094-55401-084.dmg` | `094-56310-084.dmg` | Restore-Ramdisk | `.dmg` ohne `.aea` (**P**); Inhalt nicht gemountet | **M** |
| **iBSS / iBEC** | `Firmware/dfu/…b520…` | gleich | gleich | DFU-Bootloader | `.im4p` (**P**) | **M**+**P** |
| **LLB / iBoot** | `Firmware/all_flash/…` | gleich | *fehlt in Recovery-Identity* | Bootloader (NOR/all_flash) | `.im4p` | **M**+**P** |
| **KernelCache** | `kernelcache.release.b520` | gleich | gleich | Kernel | inventarisiert | **M** |
| **SEP** | `sep-firmware.b520…` | gleich | *fehlt* | Secure Enclave | `.im4p` | **M** |
| **DeviceTree** | `DeviceTree.b520ap.im4p` | gleich | gleich | DT | `.im4p` | **M** |

LLB Build-String (**S**): `iBoot-13822.120.5~322` (unter Manifest-Eintrag LLB).

---

## 7. Komponentenklassen (Punkt 7)

### 7.1 Normales OS-Image — **M**+**P**

- Pfad: `094-55588-081.dmg.aea`
- Genutzt von Erase- und Upgrade-Identity als `Manifest.OS`
- Begleiter: `.aea.trustcache`, `.aea.mtree`, `.aea.root_hash`
- `Personalize` am OS-Eintrag: **false** (**M**); Volume-Metadaten/TrustCache oft `Personalize=true`

### 7.2 Recovery-Image — **M**+**P**

- Pfad: `094-55306-084.dmg.aea`
- Nur Identity **Recovery Customer Install** (`Ap,OSReleaseType = Darwin Recovery`)
- Deutlich kleiner als Normal-OS → separates Recovery-Volume (**M**+Größenvergleich **P**)

### 7.3 Restore-Ramdisk — **M**+**P**

- Erase/Recovery: `094-56310-084.dmg` + Trustcache  
- Upgrade: `094-55401-084.dmg` + Trustcache  
- `Personalize=true` (**M**)
- Nicht als AEA benannt → typische Restore-Ramdisk-Form; **Inhalt nicht geprüft** (kein Mount)

### 7.4 Bootloader — **M**+**P**

| Datei | Rolle |
|-------|--------|
| `Firmware/dfu/iBSS.b520.RELEASE.im4p` | DFU stage-1 |
| `Firmware/dfu/iBEC.b520.RELEASE.im4p` | DFU stage-2 / bring-up |
| `Firmware/all_flash/LLB.b520.RELEASE.im4p` | Low-Level Bootloader |
| `Firmware/all_flash/iBoot.b520.RELEASE.im4p` | iBoot |

`RestoreRequestRules` nennen Bedingung **`ApInRomDFU`** (**S**/Manifest-Keys) — benannter DFU-Kontext für Ticket-Aktionen.

### 7.5 Nebenprozessor-Firmware — **M**+**P**

| Manifest-Key | Pfad | Domäne (**V** wo nicht explizit) |
|--------------|------|----------------------------------|
| SEP / RestoreSEP | `sep-firmware.b520.RELEASE.im4p` | Secure Enclave |
| AOP | `aopfw-b520aop.RELEASE.im4p` | Always-On Processor |
| ACIBT | `BT_FW_m9.im4p` | Bluetooth |
| ACIWIFI | `wifi_armv7r_m9_rtkit_image.im4p` | Wi‑Fi |
| GFX | `armfw_g11m.im4p` | GPU |
| ANE | `h11_ane_fw_mercury.im4p` | Neural Engine |
| SIO | `SmartIOFirmware_ASCv2.im4p` | SmartIO |
| RTP / RestoreRTP | `rtpfw.im4p` | RTP |
| Rap,RTKitOS / Rap,SoftwareBinaryDsp1 | `Rose/r1hp0/ftab.bin` | Rose/U1-Familie (**V** Name „Rose“) |

---

## 8. Keyword-Suche (nur Metadaten/Pfade)

| Begriff | Fund | Stufe |
|---------|------|-------|
| **AudioAccessory** | `SupportedProductTypes` / `Ap,ProductType` | **M** |
| **restore** | `Restore.plist`, `RestoreVersion.plist`, viele Manifest-Keys (`RestoreRamDisk`, …) | **M**/**P** |
| **recovery** | Variant `Recovery Customer Install`, Key `RecoveryVariant`, `SupportedProductTypeIDs.Recovery` | **M** |
| **dfu** | Pfad `Firmware/dfu/`, Key `SupportedProductTypeIDs.DFU`, Rule-Condition `ApInRomDFU` | **P**/**M**/**S** |
| **iBoot** | Datei `iBoot.b520…`, Keys `IsLoadedByiBoot*`, Build-String unter LLB | **P**/**S** |
| **LLB** | Manifest + Datei `LLB.b520…` | **M**/**P** |
| **ramdisk** | Manifest-Key `RestoreRamDisk` (nicht im Dateinamen) | **M** |
| **personalized / Personalize** | flächendeckend `Info.Personalize` true/false | **M** |
| **ApNonce / SepNonce** | **keine Literale** in extrahierten Plists | — (negativer Befund **S**) |
| **USB** | **kein** Treffer in Plists/Dateinamen | — |
| **ftap / ftsp / rfta / rfts** | Manifest-Keys ohne Path (Ticket-Platzhalter) | **M**; Nonce-Bezug **V** |

---

## 9. Lesbarkeit / Verschlüsselung

| Typ | Beispiel | Einschätzung | Stufe |
|-----|----------|--------------|-------|
| Plist | BuildManifest, Restore, SystemVersion | klartext XML/binary plist, gelesen | **S** |
| Trustcache | `*.trustcache` | extrahiert; strukturierte Blobs | **P** |
| root_hash | `*.root_hash` | IM4P-Hülle Tag `isys` | **S** |
| AEA DMG | `*.dmg.aea` | Dateiname = Apple Encrypted Archive; ohne Keys nicht lesbar | **P** |
| Restore DMG | `094-55xxx.dmg` | nicht gemountet; oft komprimiertes Ramdisk-Image | **P** + Inhalt **V** |
| im4p | iBSS/iBoot/SEP/… | Image4 Payload, üblich verschlüsselt+signiert; **nicht** geöffnet | **P**/**V** |
| kernelcache | `kernelcache.release.b520` | nur Größe inventarisiert | **P** |
| mtree | `*.mtree` | groß, nicht extrahiert | **P** |

---

## 10. Benannte Boot-/Restore-Modi (aus dieser IPSW)

| Modus / Signal | Wo | Stufe |
|----------------|-----|-------|
| Erase Install | Variant + `RestoreBehavior=Erase` | **M** |
| Upgrade Install | Variant + `RestoreBehavior=Update` | **M** |
| Recovery Customer Install / Darwin Recovery | Variant + `Ap,OSReleaseType` | **M** |
| DFU (Produkt-ID-Liste) | `Restore.plist` `SupportedProductTypeIDs.DFU` | **M** |
| Recovery (Produkt-ID-Liste) | `SupportedProductTypeIDs.Recovery` | **M** |
| ApInRomDFU | `RestoreRequestRules` Conditions | **S** |
| Image4 required | `ApRequiresImage4` in Rules | **S** |

Kein USB-PID und kein „Normal mode“-String in der IPSW — Normalbetrieb ist Host-seitig (`0x12b0`), nicht Bundle-Metadatum (**V**/externe Quelle).

---

## 11. Was nicht getan wurde

- Kein vollständiger IPSW-Download auf Disk als Arbeitskopie nötig (Range-Extraktion)  
- Kein Mount/Decrypt von AEA/DMG  
- Kein `img4`/`irecovery`-Flash, kein Patch, kein Resign  
- Kein Blind-`strings` über alle Binaries  

---

## 12. Offene Fragen (→ IDs aus §1b)

1. **K11** — Was enthalten die Restore-Ramdisk-DMGs? (nur nach read-only Mount)  
2. **Recovery-OS** — funktionaler Unterschied zu Normal-OS außer Größe/`Darwin Recovery`?  
3. **Identity-Lücken** — warum fehlen LLB/iBoot/SEP in Recovery-Identity?  
4. **K2/K3/K5** — welche USB-PIDs korrelieren mit `0x22008006`?  
5. **K6/K7** — wo entstehen ApNonce/SepNonce trotz fehlender Literale?  
6. **K10** — `Apple TVOS` vs. audioOS-Branding?  
7. **T1–T6** — welche Übergänge löst ein offizieller Finder-Restore tatsächlich aus? (nur mit beobachtetem Restore, bisher nicht gemacht)  

---

## 13. Artefakte

| Pfad | Beschreibung |
|------|--------------|
| `exports/ipsw_AudioAccessory5,1_23L471/meta/zip_listing.txt` | vollständige ZIP-Liste |
| `exports/ipsw_AudioAccessory5,1_23L471/meta/identities.json` | Identity-Zusammenfassung |
| `exports/ipsw_AudioAccessory5,1_23L471/meta/classification.json` | Dateiklassen |
| `exports/ipsw_AudioAccessory5,1_23L471/plists/*` | extrahierte Plists |
| `docs/RESTORE_PATH_ANALYSIS.md` | Host-Restore-Pfad (Ergänzung) |
