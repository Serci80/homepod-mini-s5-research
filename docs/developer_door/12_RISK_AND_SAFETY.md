# 12 — Risk and Safety

## In dieser Spur eingehalten / dokumentiert

- Read-only Queries am Image-Mounter (Tool-Header + Logs)
- Kein MountImage/UnmountImage im Query-Probe
- Open-Doors-Sweep: `no_mount_no_roll`
- ddiServices mit `--no-auto-mount-ddis` in einem belegten Lauf

## Risiken bei Fortsetzung

| Aktion | Risiko |
|--------|--------|
| MountImage / Enable DDI mit falschem Bundle | Gerät/Host-Fehler; unklarer Zustand |
| RollPersonalizationNonce | Zustandsänderung Personalization |
| ReceiveBytes + großer Upload | Schreibpfad; Partial-State möglich |
| EnterRecovery (andere Spur) | Hängen in Recovery ohne Software-Exit |
| Unpair / Credentials-Modify | Pairing-Verlust |

## Empfehlung

Keine Mount-/Roll-/Restore-Aktionen ohne explizite Freigabe und Backup-Strategie (Finder-Restore als bekannter, aber schwerer Rückweg).
