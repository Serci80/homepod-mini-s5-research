# Forschungsplan (Leitfrage-gebunden)

**Aktualisiert:** 2026-07-16 (Operator-STOP: kein Power-A/B-Repeat)  
**Leitfrage:** Welche Eigenschaften sind für die beobachteten USB-Zustände tatsächlich erforderlich, und welche Hardware könnte sie ebenfalls bereitstellen?

---

## 1. Power-A/B nach Restore — warum vorgeschlagen, warum **nicht** erneut

### Warum der Orchestrator Power-A/B anbot
Hypothese: Nach Wipe/Restore könnte sich die **USB→RTSP-Policy** ändern; Power-only wäre der Kontrast zu post_mac (RTSP=0), analog G5b.

### Warum das **keine neuen Erkenntnisse** liefert
| Bereits belegt | Quelle | Label |
|----------------|--------|-------|
| Mac-USB → Browse=0, RTSP=0 | G5b mac1/mac2b, coldboot#6, #7–#11 | BEWIESEN |
| Power-only → Browse=1, RTSP=1 | G5b power, coldboot#5, matrix#7 | BEWIESEN |
| Zyklus reversibel Mac↔Power↔Mac | G5b MAC1→POWER→MAC2B | BEWIESEN |
| Nach **Update** Gate unter Mac weiter RTSP=0 | G3 update after+post_mac | BEWIESEN |
| Nach **Restore** Gate unter Mac weiter RTSP=0 | G3 restore post_mac_01..06 | BEWIESEN |

Power-A/B nach Restore würde nur erneut zeigen: „ohne Mac-Host öffnet Consumer-Audio“. Das ist **kein** neuer Faktor für die Leitfrage und **kein** neuer USB-PID.  
Hypothese „Restore zerstört Power-only-Pfad“ hat **keine** positive Evidenz und widerspricht Plattformverhalten (Consumer-Betrieb ist der Normalzustand).

**Entscheidung:** Post-Restore Power-A/B = **SKIP / bereits abgeschlossen** (geerbt aus G5b + coldboot + matrix#7). Orchestrator gestoppt (Operator STOP 2026-07-16).

---

## 2. Pflichtmatrix — Korrektur Status

| # | Status neu | Begründung |
|---|------------|------------|
| 1–4, 5–7 Power/Mac | DONE | unverändert |
| 21 Update Power-Nachlauf | DONE (geerbt) | Mac-Persistenz gemessen; Power-Repeat unnötig |
| 22 Restore | DONE | `20260716_175927_G3_restore_dfu` |
| 23 nach Restore | DONE | Mac post_mac ausreichend; Power SKIP |
| 26 kritische Tests nach Restore | DONE (Mac) | Gate persist; Power SKIP |

---

## 3. Bekannte USB-Zustände → erforderliche Eigenschaften (Synthese)

| Beobachteter Zustand | Erforderliche Eigenschaften (minimal) | Nicht erforderlich (ausgeschlossen) | Alt-Hardware-Kandidat |
|----------------------|----------------------------------------|-------------------------------------|------------------------|
| BootedOS `0x12B0` + Gate (RTSP zu) | USB-**Datenhost**, der Pod enumeriert (Composite Mux+NCM, Sink≈500) | Mux/Finder/NCM-Traffic; HostAttached allein | ❓ jeder USB-Host mit erfolgreicher Enum — **ungetestet außer Mac** |
| Power-only / USB `none` + RTSP offen | VBUS/Netzteil **ohne** Host-Enum | Mac-Pairing bleibt oft „available“ | jedes kompatible USB-C-Netzteil |
| Recovery `0x1281` | Soft `EnterRecovery` / Restore-Pfad | DFU | Apple MobileDevice-Host |
| RestoreOS `0x12AC` | Offizielle Restore-Session (Finder) | Consumer-DFU | Apple Restore-Stack |
| DFU `0x1227` | **unbekannt** — unter Soft+Restore **nicht** exponiert | PutIntoDFU (No-Op), EnterRecovery, Finder Restore | Factory/MRE/SWD — nicht Consumer-USB |

**usbliter8-Pfad:** braucht Bit-Level-FS-Host + Race-Timing **und** Ziel-PID `0x1227`. Ohne DFU ist Alternativ-MCU-Spike spekulativ (siehe `USBLITER8_REQUIREMENTS.md`).

---

## 4. Nächster Schritt mit **neuem** Informationsgewinn

### H-PROP-1 — Fremdhost-Enumeration → **BLOCKED**
Kein Nicht-Mac-USB-Host im Inventar (kein Pi/Linux an USB, kein SSH-Ziel).  
**Nicht planen**, bis Hardware vorhanden. Markiert BLOCKED.

### H-IPSW-1 — ✔ Phase 1 DONE (2026-07-16)
Run `20260716_182847_H_IPSW1_full`: Full-IPSW analysierbar; `mediaremoted` trägt `isUsingWiredEthernet` + `homepodDemoMode`; `AirPlayReceiver` implementiert RTSP/AirTunes **ohne** USB-Literale.

### Priorität (Operator): **DFU-Entry > Listener**

Leitfrage DFU: Welche HW-/Boot-/Power-/USB-Bedingung unterscheidet Recovery/BootedOS von echtem Apple-DFU `0x1227`?

### Als Nächstes (Analyse — Software-Track, 2026-07-18)

**Freigabe:** Desktop-Zugriff + Code-Änderungen — `docs/SOFTWARE_TRACK.md`  
**Pads:** USB-PID unverändert `0x12B0` (4784) — Spur geschlossen für Mode-Entry.

1. Host/MobileDevice/AMP: Soft-Hebel kartieren (LunaPod MRE-Doku einbinden)  
2. SecureROM `0x1227`: weiter nur Analyse — Force = MRE/SWD, Consumer-Soft negativ  
3. Tools im Repo für State-Watch / Soft-APIs pflegen  
4. ❌ Pad-Retry auf PID · ❌ Soft-/Restore-Repeat ohne Auftrag · ❌ usbliter8 ohne DFU  

### H-IPSW-1b ✔ DONE
`evidence/runs/20260716_182847_H_IPSW1_full/xref_1b/CONCLUSION.md`

### Bewusst **nicht**
- Post-Restore Power-A/B  
- H-PROP-1 ohne Fremdhost  
- Pad-Scan für USB-Mode (Negativ 2026-07-18)  
- usbliter8 am HomePod ohne `0x1227`  

---

## 5. Stop-Regeln (ergänzt)

- Abgeschlossene A/B-Phänomene nicht „zur Vollständigkeit“ nach Flash wiederholen, außer **konkrete** Hypothese mit erwartetem abweichendem Outcome.  
- Nächster Test muss eine **offene Zelle** in der Eigenschaftsmatrix füllen.
