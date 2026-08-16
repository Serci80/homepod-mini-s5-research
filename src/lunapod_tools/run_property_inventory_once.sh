#!/bin/bash
# run_property_inventory_once.sh — single read-only inventory via remotectl + lockdown probe.
# No SetValue, Reboot, Restore, Recovery actions.

set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TS="$(date +%Y%m%d_%H%M%S)"
RAW="$ROOT/logs/raw"
RED="$ROOT/logs/redacted"
EXP="$ROOT/exports/homepod_property_inventory"
mkdir -p "$RAW" "$RED" "$EXP"

CAND="$EXP/property_inventory_candidates.tsv"
META_PREFIXES='^(Boot|iBoot|Firmware|Production|Security|Recovery|Restore|Image4|Nonce|Silicon|Hardware|USB)'

MD_BIN="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
AMP_BIN="/System/Library/PrivateFrameworks/AMPDevices.framework/Versions/A/Support/AMPDevicesAgent"

echo "Generating candidates..."
{
  echo -e "key_source\tdomain\tkey"
  strings "$MD_BIN" 2>/dev/null | rg "$META_PREFIXES" | rg '^[A-Za-z][A-Za-z0-9_]*$' | rg -v 'Handle|Callback|Listener|Dictionary|Function|Mux|Disabled|Connect|Examine|Receive|Send|Wait|Save|IntNew|IntDisable|IntCF|CreateFiltered|GetRunLoop|SetDispatch|Close|Attach|Detach|Paired|Environment|PortController|Exclusive|DeviceNotification|Service$|Thread$|Fiber$|MobileDevice|Override$|Failed$|Error$|Logs$|Host$|Internal$|Behavior$|Applications$|Partially|Preserve|Refused|SystemFiles|Timeout$|FromiCloud|MobileSync|infoFile|payload_version|errorID$|bundle_X|resource_X|TestStage|Test$|EANNuke|Booting$|^Restore$|^Recovery$|^Production$|^Nonce$|^Firmware$|^USB$|^USBC' | sort -u | while read -r k; do
    echo -e "MobileDevice_strings\t(global)\t$k"
  done
  strings "$AMP_BIN" 2>/dev/null | rg "$META_PREFIXES" | rg '^[A-Za-z][A-Za-z0-9_]*$' | rg -v 'Handle|Callback|Thread$|Fiber$|MobileDevice|FromBackup|DontCopy|FindMy|Partially|Preserve|Refused|SystemFiles|Timeout$|FromiCloud|MobileSync|infoFile|payload_version|errorID$|^Restore$|^Recovery$|^Firmware$' | sort -u | while read -r k; do
    echo -e "AMPDevicesAgent_strings\t(global)\t$k"
  done
  # Known device properties from prior remotectl show (prefix-filtered)
  for k in BootSessionUUID HardwarePlatform HWModel HWModelDescriptionForUserVisibility Image4CryptoHashMethod Image4Supported RestoreLongVersion SecurityDomain EffectiveSecurityModeAp EffectiveSecurityModeSEP CertificateSecurityMode OSInstallEnvironment SigningFuse EffectiveProductionStatusAp EffectiveProductionStatusSEP CertificateProductionStatus; do
    echo -e "remotectl_show_ncm1\t(global)\t$k"
  done
  echo -e "MobileDevice_strings\tcom.apple.disk_usage\tAmountRestoreAvailable"
} > "$CAND"

# Dedupe by key (keep first source)
awk -F'\t' 'NR==1{print; next} !seen[$3]++{print}' "$CAND" > "${CAND}.dedup"
mv "${CAND}.dedup" "$CAND"

# remotectl phase
RC_OUT="$RAW/${TS}_property_inventory_remotectl.stdout.txt"
echo "PROBE_START	property_inventory_remotectl" > "$RC_OUT"
echo "TARGET	ncm-1" >> "$RC_OUT"
echo "SOURCE	remotectl_get-property" >> "$RC_OUT"
tail -n +2 "$CAND" | while IFS=$'\t' read -r src dom key; do
  out=$(/usr/libexec/remotectl get-property ncm-1 "$key" 2>&1) || true
  rc=$?
  readable=no
  val="-"
  typ="-"
  if echo "$out" | rg -q '^remotectl: No such property'; then
    status=NOT_FOUND
    rc_detail="no_such_property"
  elif echo "$out" | rg -q '^remotectl:'; then
    status=FAIL
    rc_detail=$(echo "$out" | head -1 | tr '\t' ' ')
  else
    status=OK
    readable=yes
    typ=scalar
    val=$(echo "$out" | tail -1)
    # sensitive: only present/not_present
    if echo "$key" | rg -iq 'Nonce|UUID|ChipID|Serial|<REDACTED_DEVICE_ID>|MAC|Address|BUID|IMEI|ECID'; then
      if [ -n "$val" ] && [ "$val" != "" ]; then val="present"; else val="not_present"; fi
    fi
  fi
  printf 'ENTRY\tkey_source=%s\tdomain=%s\tkey=%s\tchannel=remotectl\treadable=%s\tstatus=%s\trc=%s\ttype=%s\tvalue=%s\tdetail=%s\n' \
    "$src" "$dom" "$key" "$readable" "$status" "$rc" "$typ" "$val" "${rc_detail:-}" >> "$RC_OUT"
done
echo "PROBE_END	rc=0" >> "$RC_OUT"

# lockdown phase
LD_OUT="$RAW/${TS}_property_inventory_lockdown.stdout.txt"
clang -o "$ROOT/tools/property_inventory_probe" "$ROOT/tools/property_inventory_probe.c" \
  "$MD_BIN" -framework CoreFoundation 2>/dev/null
UDID=$(/usr/libexec/remotectl get-property ncm-1 UniqueDeviceID 2>/dev/null | tail -1 | sed 's/.*=> //' || true)
"$ROOT/tools/property_inventory_probe" "$CAND" ${UDID:+"$UDID"} > "$LD_OUT" 2> "$RAW/${TS}_property_inventory_lockdown.stderr.txt" || true

# redact
for f in "$RC_OUT" "$LD_OUT"; do
  base=$(basename "$f")
  sed -E \
    -e 's/(UniqueDeviceID|<REDACTED_DEVICE_ID>|SerialNumber|<REDACTED_DEVICE_ID>)(=>|:|=)[^[:space:]]+/\1=[REDACTED]/g' \
    -e 's/[0-9]{16,}/[REDACTED-ID]/g' \
    "$f" > "$RED/${base}"
done

cp "$CAND" "$EXP/"
cp "$RED/$(basename "$RC_OUT")" "$EXP/live_remotectl_redacted.txt"
cp "$RED/$(basename "$LD_OUT")" "$EXP/live_lockdown_redacted.txt"
echo "$TS" > "$EXP/run_timestamp.txt"
echo "DONE $TS"
