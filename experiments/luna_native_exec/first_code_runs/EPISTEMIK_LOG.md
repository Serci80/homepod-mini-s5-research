# Epistemik-Log — warum welcher Weg (dauerhaft)

Kurzformat pro Eintrag: **Beobachtung** → **Hypothese** → **Entscheidung**

---

## 2026-11-26 — Regelkorrektur (Nutzer)

**Beobachtung:** Wiederholtes Zurücklenken zu Portal/tvOS nach Neben-Spur-Fehlschlägen.  
**Hypothese:** Portal-blockiert Installd — **stark**, aber nicht der einzige theoretische Exec-Pfad.  
**Entscheidung:** Portal **nicht** als Default-Antwort; parallel Schema-Lücken schließen (`installroot.configuration`, `projectsetinstall`).

---

## installroot (2026-11-26)

| Typ | Inhalt |
|-----|--------|
| Beobachtung | `configuration` muss NSDictionary sein; `listroots` → ActionError 5 |
| Hypothese | DarwinUp-Root könnte XCTest/Project-Set ohne klassisches `installapp` ermöglichen |
| Grenze | **Noch nicht** — Schema unvollständig, kein „Policy tot“ |
| Verworfen? | **Nein** — weiter nur mit Reverse aus DDI/Xcode, nicht blind raten |

---

## Portal / Xcode (2026-11-26)

| Typ | Inhalt |
|-----|--------|
| Beobachtung | `-allowProvisioningDeviceRegistration` ändert Fehlertext nicht; 0 tvOS-Profile |
| Hypothese | iPod-Portal-Eintrag erklärt leeren tvOS-Enumerator |
| Grenze | **Install-Pfad über tvOS-Dev-Profil** ohne Portal-Eingriff: **nicht** nachgewiesen |
| Entscheidung | Tracker behalten; **nicht** jede Runde Portal-CTA — nur wenn Nutzer Portal-Freigabe gibt |

---

## Mac usbliter8 ohne Pico

| Typ | Inhalt |
|-----|--------|
| Beobachtung | `UsbHostExploitBlocked` für `raw_token_data` im Repo-Contract |
| Grenze | **Architektur P1+P6** auf xHCI — wiederholt testen bringt nichts ohne neuen Host-Backend-Entwurf |
| Entscheidung | **Pausiert** bis Host-Implementierung mit Bit-Timing-Nachweis existiert; nicht „unmöglich“ für alle Ewigkeit, aber **nicht** aktiver Hebel |

---

## 2026-11-26 — H-IX-PROFILE (neu)

| Typ | Inhalt |
|-----|--------|
| Beobachtung | Mit `ProvisioningProfiles: [ios-wildcard-bytes]` scheitert IX an **Asset-Stream** (`Received EOF … 510099 bytes`), nicht am ersten Profil-Decode |
| Hypothese | Separater IX-Pfad könnte anders reagieren als `devicectl` — **offen**, aber Paketformat/AssetSize zuerst klären |
| Entscheidung | Nächster Schritt: echtes `.ipa` (`LunaProbe2.ipa`), kein ad-hoc-Zip |

## 2026-11-26 — H-DDI-AUDIOOS TSS live

| Typ | Inhalt |
|-----|--------|
| Beobachtung | **tvOS-Referenz-Cryptex** → TSS **ok**, Ticket ~2977 B am Bench (Gerät akzeptiert Signatur-Anfrage) |
| Beobachtung | **audioOS-Kandidat** → kein Build-Identity-String `Developer Disk Image Cryptex` in Manifest |
| Hypothese | Personalisierte **AudioAccessory-DDI** könnte Shims/`installroot` erweitern — **noch nicht** mountbar ohne Manifest-Fix |
| Grenze | Manifest-Patch allein reicht nicht; Variant-Name muss zu `pymobiledevice3` Cryptex-Erwartung passen |

## 2026-11-26 — ProjectSet

| Typ | Inhalt |
|-----|--------|
| Beobachtung | `projectsetinstall` **nicht** in RSD-Feature-Liste; Action-Invoke „not supported“ |
| Entscheidung | Spur **pausiert** bis Feature auf Peer erscheint oder andere OS-Version |

## 2026-11-26 — DDI v3 + TSS audioOS Cryptex

| Typ | Inhalt |
|-----|--------|
| Beobachtung | tvOS-Quelle nutzt Variant **`Cryptex Developer Disk Image`**, nicht `…Disk Image Cryptex` |
| Beobachtung | Assembler v3 klont → **`Customer audioOS Developer Disk Image Cryptex`**; pymobiledevice3 findet Identity |
| Grenze (TSS) | Apple: **„This device isn't eligible for the requested build.“** — Ticket **nicht** ausstellbar mit tvOS-Cryptex-DMG + audioOS-Chip-Tags |
| Entscheidung | **Neue Fähigkeit:** belastbare Personalisierungsgrenze; kein Host-DDI-Mount auf diesem Pfad ohne echte AudioAccessory-Cryptex-Quelle |

## 2026-11-26 — `ix_install_chain_meter.py` (Korrektur)

| Typ | Inhalt |
|-----|--------|
| Beobachtung | Host-Transfer bei korrekter `AssetSize` **ohne Fehler**, volle Bytes (~84 KiB) |
| Beobachtung | Frische Bundle-IDs: **0 IX-XPC-Events** bis Timeout; **kein** LS-Record |
| Beobachtung | `com.luna.processwatch01`: oft **~70 ms** IX-Handler-Fehler; Reboot → einmal **stiller** Install, danach Uninstall wieder Handler-Fehler |
| Grenze | Stille ≠ Transfer auf Gerät beendet; Reboot ≠ Session geheilt |
| Entscheidung | Siehe `IX_CHAIN_METER_VERDICT_20261126.md` — weiter messen, nicht raten |

## Weiter offen (keine feste „nur drei“-Liste)

- `installroot.configuration` Schema (DDI-Strings, Xcode-Binaries)
- Device-seitige Asset-Annahme (jenseits Host send_file_transfer)
- AudioAccessory-Cryptex-Quelle (nicht tvOS-DMG-Rebadge) — sonst TSS bleibt „not eligible“