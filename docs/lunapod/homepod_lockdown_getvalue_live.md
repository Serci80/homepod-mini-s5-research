# Lockdown GetValue Live-Probe — HomePod <REDACTED_NAME>

**Datum:** 2026-07-10  
**Projekt:** LunaPod_Export  
**Zeitstempel:** `20260710_140428`  
**Quellcode:** `tools/lockdown_getvalue_live.c`  
**API:** `AMDeviceConnect` → `AMDeviceStartSession` → `AMDeviceCopyValue` (Domain `NULL`) → `AMDeviceStopSession` → `AMDeviceDisconnect`  
**Lauf:** erfolgreicher Probe-Lauf `probe2` (nach Korrektur der `CopyValueWithError`-Signatur im ersten Versuch)

---

## 1. Kurzstatus

| Feld | Wert |
|------|------|
| Session aufgebaut | **ja** (`AMDeviceStartSession` = 0) |
| Pairing akzeptiert | **ja** (`AMDeviceIsPaired` = 1) |
| Quelle der Key-Werte | **Lockdown GetValue** (`AMDeviceCopyValue`) |
| Unerwarteter Abbruch | nein |
| Weitere Services | keine (`StartService` nicht aufgerufen) |

---

## 2. Session-Ablauf (Lockdown)

| Schritt | Rückgabecode |
|---------|--------------|
| `AMDeviceNotificationSubscribeWithOptions` (RemoteXPC + USBMux) | 0 |
| Gerät gewählt (UDID = RSD `UniqueDeviceID` von `ncm-1`) | InterfaceType 1 |
| `AMDeviceIsPaired` | 1 |
| `AMDeviceConnect` | 0 |
| `AMDeviceStartSession` | 0 |
| 10× `AMDeviceCopyValue(device, NULL, key)` | siehe §3 |
| `AMDeviceStopSession` | 0 |
| `AMDeviceDisconnect` | 0 |

Erster Compile-/Laufversuch (`probe`): falsche Signatur von `AMDeviceCopyValueWithError` → ProductType schlug fehl → sauber StopSession/Disconnect. Danach Signatur korrigiert, Preferenz auf `AMDeviceCopyValue`; zweiter Lauf (`probe2`) vollständig erfolgreich.

---

## 3. GetValue-Ergebnisse (Domain = NULL)

| Key | Status | Typ | Wert | API | err_code | Quelle |
|-----|--------|-----|------|-----|----------|--------|
| ProductType | OK | CFString | `AudioAccessory5,1` | AMDeviceCopyValue | 0 | Lockdown GetValue |
| ProductVersion | OK | CFString | `26.5` | AMDeviceCopyValue | 0 | Lockdown GetValue |
| BuildVersion | OK | CFString | `23L471` | AMDeviceCopyValue | 0 | Lockdown GetValue |
| DeviceClass | OK | CFString | `AudioAccessory` | AMDeviceCopyValue | 0 | Lockdown GetValue |
| HardwareModel | OK | CFString | `B520AP` | AMDeviceCopyValue | 0 | Lockdown GetValue |
| BoardId | OK | CFNumber | `34` | AMDeviceCopyValue | 0 | Lockdown GetValue |
| ChipID | OK | CFNumber | `32774` | AMDeviceCopyValue | 0 | Lockdown GetValue |
| PasswordProtected | OK | CFBoolean | `false` | AMDeviceCopyValue | 0 | Lockdown GetValue |
| DeviceName | OK | CFString | `<REDACTED_NAME>` | AMDeviceCopyValue | 0 | Lockdown GetValue |
| ProtocolVersion | OK | CFString | `2` | AMDeviceCopyValue | 0 | Lockdown GetValue |

---

## 4. Nur zur Geräteauswahl (nicht Lockdown GetValue)

| Datum | Quelle | Zweck |
|-------|--------|-------|
| UDID von `ncm-1` | RSD: `remotectl get-property ncm-1 UniqueDeviceID` | Auswahl des HomePod vor der Session |
| CoreDevice-Status | `devicectl list devices` → `<REDACTED_NAME>` `available (paired)` | Vorab-Snapshot |

---

## 5. Nicht ausgeführt

- `AMDeviceStartService` / SecureStartService  
- Pair / Unpair / ValidatePairing (ändern)  
- SetValue / RemoveValue  
- Tunnel / netcat / relay / setup-ssh  
- Dateiübertragung / Reboot / Restore  

---

## 6. Build

```bash
clang -o tools/lockdown_getvalue_live tools/lockdown_getvalue_live.c \
  /System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice \
  -framework CoreFoundation
./tools/lockdown_getvalue_live "<UDID-von-ncm-1>"
```

Binärdatei lokal gebaut und ausgeführt; **nicht** im ZIP enthalten.

---

## 7. Logs / Export

- Roh: `logs/raw/20260710_140428_*`  
- ZIP: `exports/homepod_lockdown_getvalue_live.zip`  
  - `homepod_lockdown_getvalue_live.md`  
  - `lockdown_getvalue_live.c`  
  - geschwärzte Logs (UDID → `[REDACTED-UDID]`)  
  - keine Binärdatei  
