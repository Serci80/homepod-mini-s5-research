# G5 – Gatekeeper Hunt CONCLUSION

**Run:** `20260715_201912_G5_gatekeeper_hunt`  
**Freigabe:** Autonomous Research (2026-07-15)  
**Destruktiv:** nein (kein Recovery/Restore)

---

## Entscheidung (warum dieser Test)

G0 hatte starke Korrelation „Mac-USB → kein HomePod-AirPlay“.  
Höchster Erkenntnisgewinn: prüfen, ob **HostAttached** der Gatekeeper ist, und Host-Prozesse/Flags finden — statt sofort Recovery.

---

## Live-Zustand bei G5 (Mac-USB)

| Signal | Wert | Label |
|---|---|---|
| USB | `0x12B0`, Sink **500** | BEWIESEN |
| HostAttached / TrustedHostAttached | **true** | BEWIESEN |
| ExternalConnected | **true** | BEWIESEN |
| `dns-sd -L Wohnzimmer (2) _airplay` | **erreichbar**, `model=AudioAccessory5,1`, **flags=`0x180404`** | BEWIESEN |
| `dns-sd -L …@Wohnzimmer (2) _raop` | **erreichbar**, `sf=0x180404`, `am=AudioAccessory5,1` | BEWIESEN |
| Browse `_airplay` 12s | **kein** Eintrag `Wohnzimmer (2)` (nur AppleTV/Mac/Samuel) | BEWIESEN |

---

## Vergleich zu G0

| Phase | AirPlay Resolve WZ2 | flags | HostAttached |
|---|---|---|---|
| G0 Mac Baseline / Reconnect | **leer** (Datei empty) | — | true |
| G0 Power-only | **OK** | `0x80404` | (kein USB) |
| G5 Mac-USB (jetzt) | **OK** | `0x180404` | true |

Differenz flags: `0x180404 − 0x80404 = 0x100000` (zusätzliches Bit unter Mac-USB jetzt).

---

## Überarbeitete Gatekeeper-Hypothesen

| ID | Hypothese | Status |
|---|---|---|
| H1 | HostAttached allein schaltet AirPlay dauerhaft aus | **widerlegt als Absolute** (G5 Gegenbeispiel) · vorherige G0-Leere bleibt BEWIESEN für *jenen* Zeitpunkt |
| H2 | Mac-USB setzt Sink 500 + HostAttached + orange Betriebsprofil (Power/UI) | **WAHRSCHEINLICH** (weiterhin konsistent) |
| H3 | AirPlay-Bonjour-**Browse** wird unter USB unterdrückt, Unicast-Resolve bleibt | **WAHRSCHEINLICH** (G5: Resolve ja, Browse nein) |
| H4 | Flag-Bit `0x100000` markiert wired/USB-Transport am AirPlay-TXT | **SPEKULATION** (Bit korreliert mit Mac-USB-Session; Semantik nicht aus Apple-Doku belegt) |
| H5 | Gatekeeper sitzt als **Zustandsmaschine** auf dem Pod (nicht ein einzelnes Lockdown-Flag) | **WAHRSCHEINLICH** (G0 leer → später Mac-USB wieder Resolve) |
| H6 | mediaremoted kennt `isUsingWiredEthernet` / HomePod demo mode | **BEWIESEN als Symbol**; Wirkung auf diesen Pod **SPEKULATION** |

---

## Host-Framework-Hinweise (nur Strings)

- `mediaremoted`: `isUsingWiredEthernet`, `homepodDemoMode`, HomePod-UI — **kein** direkter `HostAttached`-String gefunden.
- `audioaccessoryd`: USB Device Manager für **Headphone/USB-Audio-Zubehör**, nicht klar HomePod-Speaker-Gate.
- `log show` 30m: keine brauchbaren Treffer (leer / Predicate zu eng oder Privacy).

**Kein** einzelner Host-Prozess als Gatekeeper für HomePod-AirPlay-Suppression **bewiesen**.

---

## Was das für die Ursache bedeutet

1. **BEWIESEN:** Es gibt kein einfaches „HostAttached ⇒ AirPlay tot“.  
2. **BEWIESEN:** Unter Mac-USB kann AirPlay/RAOP per Resolve weiterhin funktionieren (`flags`/`sf` mit Extra-Bit).  
3. **WAHRSCHEINLICH:** Der früher beobachtete Komplettausfall (G0) war ein **Zwischenzustand** (Boot/Attach-Timing) oder Browse-Bias; Gatekeeper wirkt eher auf **Advertising-Modus / Multicast-Sichtbarkeit / TXT-Flags** als auf totalen Stack-Kill.  
4. **SPEKULATION:** Interne Entscheidung = USB-Attach-Event → Power-Profil (500 mA, LED) parallel zu AirPlay-Flag-Update (`0x100000`) und optional temporärem Advertising-Pause.

---

## Nächster sinnvollster Test (noch nicht Recovery)

**G5b – Timing-Korrelation (non-destruktiv):**  
Mac-USB ab → 90s Power-only (AirPlay Browse+Resolve+flags) → Mac an → alle 10s Resolve/Browse/flags für 2 Min.  

Erwartet: Moment des Flag-Wechsels `0x80404→0x180404` und ob Browse jemals `Wohnzimmer (2)` zeigt.  

**Recovery/Restore:** derzeit **kein** Erkenntnisgewinn für Gatekeeper → aufgeschoben.

---

## Forschung beenden?

**Nein** — Ursache „eine Lockdown-Variable“ ist widerlegt; Zustandsmaschine/Flags noch unvollständig belegt.  
Hardwaregrenze noch nicht erreicht.
