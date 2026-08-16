# Source INDEX

## tools/ (C-Quellen)

| Datei | Zweck | Schreibaktionen |
|-------|-------|-----------------|
| `image_mounter_query_probe.c` | Read-only Queries an `com.apple.mobile.mobile_image_mounter` | keine (explizit no Mount/Upload/Restore) |
| `image_mounter_receivebytes_probe.c` | ReceiveBytes-Protokolltests | ReceiveBytes (historisch; kein MountImage) |
| `ddi_service_discovery.c` | SecureStart-Sweep erwarteter DDI-Dienste | Connect only |

## scripts/

| Datei | Zweck |
|-------|-------|
| `run_ddi_service_map.sh` | Orchestriert Image-Mounter-State + ddiServices + Discovery |
| `run_image_mounter_receivebytes_probe.sh` | Build/Run ReceiveBytes-Probe |
| `host_ddi_asset_hunt.sh` | Host-seitige Suche nach AudioAccessory-DDI |

Binaries werden nicht publiziert.
