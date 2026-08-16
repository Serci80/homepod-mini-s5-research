# Arbiter – Eingeschränktes Betriebsprofil am Mac-USB

**Auftrag:** Nur vorhandene Desktop-Evidenz. Keine neuen Theorien ohne Daten.  
**Quellen:** HomePod_Recovery_Research, HomePod_Developer_Door_Research, LunaPod_Export(+2), HomePod_Audio_Research_Working, Desktop-Captures `homepod_*`, LUNA-HW-001…008.

**Kennzeichnung:** **BEWIESEN** · **WAHRSCHEINLICH** · **SPEKULATION** · **FEHLT**

---

## 1. Eindeutig bewiesen (Messdaten)

| Aussage | Beleg |
|---|---|
| Unter Mac-USB: BootedOS PID **0x12B0**, Product „HomePod“, audioOS läuft (26.5/23L471, iBoot lesbar) | HW-001 IDENTITY; HW-008 `usb_decode_*`; Lockdown `_global_.pass1.plist` |
| Orange-Blinken **≠** Recovery (`0x1281`); Recovery wäre anderes USB-PID | HW-001 RESULT: „Orange LED: NOT equivalent to USB Recovery“; irecovery fail |
| Composite: Mux + 2× NCM → usbmuxd + en12/en13 | HW-008 `ioreg_homepod_r_*`; iface map |
| Sink: **`UsbPowerSinkAllocation=500`**, Host **`kUSBBusCurrentAllocation=500`**, Port-Limit 3000 mA | HW-008 `power_pd_*`; HW-002 `hpm_power_*` / `power_*` |
| Lockdown: **`HostAttached=true`**, **`TrustedHostAttached=true`**, **`ExternalConnected=true`**, `HasBattery=false` | HW-008 plists |
| Unter dokumentiertem Mac-USB (2026-07-15): HomePod **`<DEVICE_NAME>` wirbt kein `_airplay`/`_raop`** | HW-007 `mdns_air_raop_browse_*`; HW-002 `dns_airplay_*` |
| „<DEVICE_NAME>“ AirPlay am 15.07. = **AppleTV14,1**, nicht HomePod | `airplay_resolve_20260715_183432.txt` |
| Trotzdem über USB-NCM: **HAP :54164** und **Companion :49153** TCP OK | HW-007/008 `hap_companion_ncm_*`, `ncm_services_*` |
| CoreDevice: connected, paired, DevMode on, **kein DDI** | `devicectl_*` |
| **Kein** A/B Power-only vs Mac-USB in den Artefakten | HW-008/007 todos; DFU-Hulk Split-Tests SKIP |
| **Kein** PD-CC-/PDO-mV-Trace | HW-002 STATUS; IOREG `PortControllerPortPDO` null |

---

## 2. Hypothesen / nicht bewiesen

| Aussage | Status |
|---|---|
| Mac-USB schaltet absichtlich ein „Service offen / Consumer gedrosselt“-Profil | **WAHRSCHEINLICH** (Korrelation Service-Stack vs. fehlendes AirPlay + Orange + 500 mA) — Kausalität und Intent **nicht** in Logs bewiesen |
| Ursache = zu wenig/falscher PD-Vertrag allein | **SPEKULATION** — kein Charger-only-Vergleich, keine PDO-mV |
| Ursache = USB-Host-Erkennung allein (`HostAttached`) | **SPEKULATION** — nie von Power entkoppelt gemessen |
| Ursache = Kombination PD + Host | **SPEKULATION** (plausibel, ungetestet) |
| AirPlay-Verlust **verursacht durch** Mac-USB | **nicht bewiesen** — am 12.07. war HomePod-AirPlay da (`AudioAccessory5,1`), Stromquelle in diesen Captures **nicht** dokumentiert; am 15.07. Mac-USB + kein HomePod-AirPlay. Zwei Zeitpunkte ≠ kontrollierter A/B |
| Orange = absichtliche Consumer-Drossel-Signalisierung | **WAHRSCHEINLICH** als UI-Zustand unter USB-Versorgung/Host — Mechanismus **SPEKULATION** |

---

## 3. Hinweise auf absichtliches eingeschränktes Profil?

**BEWIESEN (Phänomen):** Unter Mac-USB gleichzeitig:
- voller Device-Service-Stack (Mux, NCM, Lockdown, CoreDevice, HAP, Companion),
- und Consumer-Indikatoren anders als „voller Speaker“-Erwartung (Orange, 500 mA, kein HomePod-AirPlay am 15.07.).

**Nicht bewiesen:** dass Apple das als spezifiziertes „Restricted Profile“ implementiert; dass genau PD oder Host der Schalter ist; dass AirPlay *wegen* USB fehlt (fehlende Power-Quelle in Jul-12-Captures).

---

## 4. Rollen der einzelnen Signale (nur aus Daten)

| Signal / Stack | Rolle in den Daten | Beweisgrad |
|---|---|---|
| **BootedOS 0x12B0** | OS läuft; nicht Recovery/DFU | BEWIESEN |
| **usbmux / Lockdown** | Host-Service-Kanal; liefert HostAttached/Battery | BEWIESEN |
| **NCM en12/en13** | IP über USB; Träger für RSD/HAP/Companion | BEWIESEN |
| **CoreDevice** | Tunnel über NCM; paired; no DDI | BEWIESEN |
| **HAP** | Sensor-Dienst TCP auch unter Mac-USB | BEWIESEN |
| **Companion Link** | TCP auch unter Mac-USB | BEWIESEN |
| **ExternalConnected** | Extern/USB-Versorgung vom Gerät gemeldet | BEWIESEN (Wert); Bedeutung „nur VBUS“ vs. „Host“ **nicht** getrennt |
| **HostAttached / TrustedHostAttached** | Pairing-Host erkannt | BEWIESEN (true unter Mac); **kein** Gegenmesswert ohne Host |
| **Sink Allocation 500 mA** | Vertrag/Alloc Host↔Device unter Mac | BEWIESEN; **nicht** dass 500 mA die Consumer-Drossel *verursacht* |
| **USB-PD** | Keine PDO/CC-Messung; nur HPM-Port + 500 mA Alloc | PD-Details **FEHLEN** |
| **AirPlay** | Fehlt in Mac-USB-Captures 15.07.; präsent 12.07. ohne Power-Doku | Korrelation **WAHRSCHEINLICH**, Kausalität **FEHLT** |

---

## 5. Enthalten die Daten schon den Auslöser (PD vs Host vs beides)?

**Nein. BEWIESEN: Auslöser ist nicht bestimmt.**

Es gibt nur den Zustand „Mac = Datenhost + Stromquelle“. Kein Messpunkt mit „Strom ohne Host“ oder „Host mit anderem PD-Vertrag“.

---

## 6. Fehlende Daten (genau)

1. **Kontrollierter Power-only-Lauf** (Apple-USB-C-Netzteil, Kabel ohne/kein Mac-Host): LED-Notiz, Zeitstempel, dns-sd `_airplay`/`_raop` für `<DEVICE_NAME>` / `AudioAccessory5,1`, optional Foto LED.  
2. **Sofort danach Mac-USB-Baseline** denselben Tag: dieselben Beobachtungen + Lockdown HostAttached/ExternalConnected + ioreg 500 mA.  
3. PD-CC-/PDO-Trace (optional, nicht für Erstentscheid nötig).  
4. Dokumentierte Stromquelle für Jul-12-AirPlay-Captures (nachträglich nicht rekonstruierbar).  
5. Orange-LED Foto unter Mac-USB (nur Textnotiz bisher).

---

## 7. Kleinster sicherster Test mit höchstem Erkenntnisgewinn

### Der eine Test (maximaler Gain)

**T1 – Power-only vs. Mac-USB, Sequenz am selben Pod, &lt;10 Min**

| Schritt | Aktion | Erlaubt | Verboten |
|---|---|---|---|
| 0 | Baseline-Notiz: derzeit Mac-USB, LED, AirPlay-Browse 15 s speichern | ja | Restore/Unpair |
| 1 | Mac-USB **vollständig** trennen | ja | Splitter/Y-Kabel |
| 2 | **Nur** Apple-USB-C-Netzteil + normalem USB-C-Kabel anstecken | ja | Passives Y; Charge-Through |
| 3 | 60–90 s warten; LED notieren (Farbe/Blink); `dns-sd -B _airplay._tcp` + Resolve wenn `<DEVICE_NAME>` / model AudioAccessory | ja | |
| 4 | Netzteil trennen; Mac-USB wie bisher; 60–90 s; LED; AirPlay-Browse; optional Lockdown HostAttached/battery + `UsbPowerSinkAllocation` | ja | |

### Erwartungen → Schluss

| Beobachtung T1 Schritt 3 (Power-only) | vs. Schritt 4 (Mac) | Schluss |
|---|---|---|
| Consumer normal (kein Orange-Gating **oder** HomePod-AirPlay wieder da) **und** unter Mac wieder eingeschränkt | starker Hinweis: **ohne USB-Datenhost** reicht Versorgung — Auslöser eher **Host-Erkennung und/oder Mac-als-Source-Profil**, nicht „Pod kann ohne PD generell nicht“ | Richtung **(2) oder (3)**; reines „immer zu wenig Volt egal wer“ **schwächt (1) allein** |
| Unter Power-only **gleich** eingeschränkt (Orange + kein AirPlay) wie am Mac | **Host allein erklärt es nicht** → eher **Versorgungs-/PD-/Netzteil-Pfad** oder anderer Faktor (WLAN/Home/State) | (1) oder anderer Confounder; T1 allein trennt dann nicht fertig |
| Power-only: AirPlay da, aber Orange bleibt / umgekehrt | Teilzustände entkoppelt → Profil ist **mehrdimensional** | dokumentieren; nicht auf eine Ursache pressen |

**Wichtig:** T1 **beweist (1) vs (2) nicht vollständig**, wenn Mac immer gleichzeitig Host+Source ist. T1 ist trotzdem der **größte Erkenntnisgewinn pro Risiko**, weil er den einzigen fehlenden Zustand „Strom ohne Mac-Host“ nachliefert.

### Was T1 bewusst nicht braucht

- Kein Y-Kabel, kein Charge-Through, kein PD-Sniffer, kein Restore.

### Optional T2 (nur wenn T1: Power-only = voll, Mac = eingeschränkt)

Ein **lab-zertifizierter** aktiver Charge-Through (Netzteil-PD + Mac-Daten) — **nicht** jetzt Pflicht; trennt dann (2) vs (3). Höheres Risiko → nur nach explizitem OK.

---

## Direkte Antwort: Welcher einzelne Test?

**→ T1 Schritt 2–3: HomePod nur am Apple-USB-C-Netzteil, 90 s, LED + HomePod-AirPlay-dns-sd.**

Das ist der kleinste sichere Schritt, der die Datenlücke „nie ohne Mac-Host gemessen“ schließt und PD-allein vs. Host-allein erstmals prüfbar macht.

---

## Arbiter-Urteil (eine Zeile)

Vorhandene Daten beweisen **das Mac-USB-Phänomen** (Service offen + Consumer-Indikatoren eingeschränkt) und **nicht** die Ursache; Ursache bestimmbar erst nach **T1 Power-only**.


---

**Update:** Erweiterte Freigabe dokumentiert in `docs/LUNA_RESEARCH_CHARTER_INVASIVE.md`. Nächster Schritt unverändert **G0 Power-only**, nicht sofort Restore.
