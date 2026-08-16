# Write-Autorisierung (HomePod mini Testobjekt)

**Status:** Nutzer hat Schreiben freigegeben. Technisch: UserClient nicht erreichbar.

## Live (2026-08-02)

```
sudo …/uvdm_write_test --write
uid=0 euid=0 write=YES
Found HomePod DataEP endpoint
IOServiceOpen: 0xe00002c1 (privilege violation)
```

| uid | Open | Artefakt |
|-----|------|----------|
| 501 | `0xe00002c2` | `write_test_user.txt` |
| 0 | `0xe00002c1` | `write_test_root.txt` |

**Fazit:** Admin **und** Entitlement `com.apple.private.AppleUVDMUserClient.access` nötig. Kein Consumer-Client mit dem Entitlement gefunden. Kein Bypass.
