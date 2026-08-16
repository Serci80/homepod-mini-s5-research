# Software-Track Execution — 2026-07-18

**Run:** `evidence/runs/20260718_153211_software_track_exec/`  
**Freigabe:** Desktop + Soft-Install/Test am Gerät (Operator)

## Live-Gerät

| Feld | Wert | Label |
|------|------|--------|
| USB | `0x12B0` BootedOS | **BELEGT** |
| Product | AudioAccessory5,1 · 26.5 / 23L471 | **BELEGT** |
| ActivationState | **Unactivated** | **BELEGT** (nach Wipe/Restore) |
| BrickState | **true** | **BELEGT** — Setup über Home-App ausstehend, kein Soft-Brick durch uns |
| HostAttached / Trusted | true | **BELEGT** |
| AFC | Root lesbar (`/`, `/Downloads`, …) | **BELEGT** |
| CoreDevice | connected (**no DDI**) | **BELEGT** |

## Was aufgespielt / getestet wurde

| Aktion | Ergebnis | Label |
|--------|----------|--------|
| `mounter query-developer-mode-status` | `true` | **BELEGT** |
| `query-personalization-identifiers` | BoardId=34, ChipID=32774, Production=true | **BELEGT** |
| `mounter auto-mount` (DDI aufspielen) | **FAIL** — `MissingManifestError` / TSS `ApBoardID` | **BELEGT** |
| Personalized DDI AudioAccessory 26.5 | **fehlt** auf dem Mac | **BELEGT** |
| Offizielles IPSW Restore | bereits erfolgreich heute (`12AC→12B0`) | **BELEGT** |
| MRE-Dylib PutIntoDFU | **fehlt** → Soft-DFU No-Op | **BELEGT** |
| Unsigned Custom-Firmware | **nicht** aufgespielt (kein sicherer/signierter Payload) | — |

**Fazit Install:** Es gibt aktuell **kein** signiertes Extra-Image (DDI), das wir auf den mini mounten können. Aufspielen = nur Apple-signierte Pfade (Finder-IPSW). DDI-Mount ist der nächste Soft-Hebel — **blockiert ohne Image**.

## Host-Soft-Grenze DFU

Kanonisiert: `docs/MRE_DFU_INFRASTRUCTURE_ANALYSIS.md` (aus LunaPod_Export).

## Neues Tool

`tools/software_host_probe.py` — USB + Lockdown + AFC + Mounter-Status (+ optional `--try-automount`).

```bash
source tools/env_mobile.sh
python3 tools/software_host_probe.py
```

## Nächste ausführbare Soft-Schritte

1. HomePod in der **Home-App** einrichten → `BrickState`/`Unactivated` klären (Operator-UI).  
2. Personalized DeveloperDiskImage für AudioAccessory/Board 34 suchen oder aus Xcode/Apple laden — dann `auto-mount` erneut.  
3. Kein EnterRecovery/PutIntoDFU-Repeat ohne neuen Auftrag (bekannt negativ/No-Op).  
4. AFC/Lockdown weiter für Read-Probes nutzen (läuft).
