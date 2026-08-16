# Redaction- und Abschlussbericht

## Methode

- Redaction erfolgte ausschließlich in `HOMEPOD_PUBLIC_RESEARCH`; Originaldateien blieben unverändert.
- Lokale Benutzerpfade wurden auf `/Users/<USER>` normalisiert.
- Konten, Benutzernamen, E-Mail-Adressen, private IP-/MAC-Adressen und UUIDs wurden ersetzt.
- ECID, UDID, Seriennummern, Geräteadressen, Nonces und private Hostnamen wurden ersetzt.
- Tokens, Passwort-/API-Key-Zuweisungen, Cookies/Sessions und Private-Key-Blöcke wurden gescannt.
- Generische technische IDs wie VID/PID, CPID, Modell, Board und VDM-Action-IDs wurden erhalten.
- Hostweite Rohinventare mit unnötigem Privacy-Risiko wurden aus der Public Copy entfernt.

## Redaction-Ergebnis

- Dateien mit mindestens einer Redaction und weiterhin enthalten: **374**
- Redaction-Ersetzungen insgesamt: **13495**
- Dateien nach Privacy-Prüfung aus der Public Copy entfernt: **19**

### Ersetzungen nach Typ

- `api_key`: 3
- `apple_usb_serial`: 10
- `cookie_session`: 90
- `device_signature`: 15
- `ecid`: 2
- `ecid_field`: 1
- `ecid_labeled`: 93
- `email`: 232
- `host_folder`: 1
- `known_device_id`: 74
- `local_path`: 2483
- `mac_address`: 1587
- `nonce`: 28
- `nonce_field`: 62
- `nonce_labeled`: 67
- `private_ip`: 517
- `serial_field`: 42
- `serial_json`: 3
- `serial_labeled`: 84
- `srnm_bracket`: 6
- `udid_field`: 6
- `udid_labeled`: 37
- `username`: 3141
- `uuid`: 4911

## Abschlussprüfung

- PUBLIC COPY FILES: **1313**
- PUBLIC COPY SIZE: **39477867 Bytes (37.6 MiB)**
- OWN SOURCE FILES: **166**
- OWN DOCUMENTATION FILES: **231**
- OWN EXPERIMENT/LOG FILES: **909**
- PATCHES: **4**
- THIRD PARTY REFERENCES: **13**
- FILES REDACTED: **374+ (inkl. Nachzug Priority-0 Evidence)**
- FILES EXCLUDED: **63 explizite Ausschlussdatensätze; davon 19 nach Privacy-Prüfung aus der Public Copy entfernt**
- POTENTIAL SECRETS REMAINING: **0**
- PERSONAL DATA REMAINING: **0**
- THIRD PARTY SOURCE TREES INCLUDED: **0**
- APPLE FIRMWARE BINARIES INCLUDED: **0**

Die vier vorgeschriebenen Nullwerte wurden mit einem vollständigen Scan über die Public Copy bestätigt.
