# 10 — Failed Attempts & Dead Ends

| Versuch | Warum | Rückgabe | Ableitbar | Nicht ableiten |
|---------|-------|----------|-----------|----------------|
| Host tvOS_DDI Auto-Mount / enableddiservices | DDI-Services aktivieren | `0xe800010f` MissingVariant board 34 chip 32774 | Host-Input fehlt für AudioAccessory | „Gerät kann kein DDI“ |
| SecureStart erwarteter DDI-Daemons | Jackpot-Dienste | `0xe8000003` | Daemons nicht exponiert ohne Enable | Protokoll kaputt |
| `devicectl … ddiServices` | Status | „not enabled“ / available false | zweite Ebene aus | Image-Mounter tot |
| QueryPersonalizationManifest | Manifest holen | InternalError Invalid ImageSignature | Lookup-Signature reicht nicht für Manifest | Image ungültig insgesamt |
| QueryCryptexNonce | Cryptex-Nonce | EOF | Endpoint bricht ab | Cryptex tot global (Lookup Cryptex war Complete) |
| Host-DDI-Hunt | audioOS DDI finden | TOOLS_OK_INPUT_MISSING | lokal kein Apple-Input | existiert nirgends |
| house_arrest Vend* | Container | InstallationLookupFailed | System-Apps nicht vendbar | installation_proxy Browse falsch |
| assertion_agent Commands | Assertions | EOF / API null | Stub | Power-Control möglich |
| Sleep/Wake notification post | separates Thema | kein Name belegt | — | mit Developer-Tür verwechseln |
| Recovery Exit SetAutoBoot+Reboot | separates Thema | RC0, blieb Recovery | Exit≠Enter | Image-Mounter betroffen |

### Falsche Annahmen, die korrigiert wurden

1. **LookupImage Complete = gemountetes DDI** — falsch / unbewiesen; DDI-Services blieben aus.
2. **developerModeStatus enabled = DDI-Services on** — widerlegt durch `ddiServicesAvailable: false`.
3. **tvOS_DDI reicht für HomePod mini** — MissingVariant.
