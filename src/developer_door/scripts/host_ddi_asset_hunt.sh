#!/bin/bash
# host_ddi_asset_hunt.sh
# Read-only: DDI toolchain vs. Apple input for HomePod mini (AudioAccessory5,1).
# One run → unambiguous VERDICT including optional source vectors.
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="${1:-$ROOT/logs/phase2/host_ddi_hunt_$STAMP}"
mkdir -p "$LOGDIR"
OUT="$LOGDIR/host_ddi_hunt.stdout.txt"
VERDICT="$LOGDIR/host_ddi_verdict.txt"
MANIFEST_SCAN="$ROOT/tools/host_ddi_scan_manifest.pl"

TARGET_CHIP_DEC=32774
TARGET_CHIP_HEX="0x8006"
TARGET_BOARD_DEC=34
TARGET_BOARD_HEX="0x22"
TARGET_PT="AudioAccessory5,1"
COREDEVICE_BIN="/Library/Developer/PrivateFrameworks/CoreDevice.framework/Versions/A/CoreDevice"
DDI_ROOT="/Library/Developer/DeveloperDiskImages"
CANDIDATE_ROOT="/Library/Developer/CoreDevice/CandidateDDIs"

EXTRA_SEARCH_ROOTS=(
  "$DDI_ROOT"
  "$CANDIDATE_ROOT"
  "/Library/Developer/CoreDevice"
  "$HOME/Library/Developer"
  "$HOME/Library/Caches/com.apple.dt.Xcode"
)

yesno() { if "$@" >/dev/null 2>&1; then echo "yes"; else echo "no"; fi; }

collect_manifests() {
  local out="$1"
  shift
  : >"$out"
  for root in "$@"; do
    [ -e "$root" ] || continue
    find "$root" -name BuildManifest.plist 2>/dev/null >>"$out" || true
  done
  sort -u "$out" -o "$out"
}

pattern_hits() {
  local pat="$1"
  shift
  local n=0 f
  for f in "$@"; do
    [ -e "$f" ] || continue
    n=$((n + $(rg -l "$pat" "$f" 2>/dev/null | wc -l | tr -d ' ')))
  done
  echo "$n"
}

# DDI-relevant files only (exclude Simulator preview / MobileAsset noise).
ddi_relevant_hits() {
  local pat="$1"
  shift
  local n=0 root
  for root in "$@"; do
    [ -e "$root" ] || continue
    n=$((n + $(find "$root" \( \
      -path '*/Simulator Devices/*' -o \
      -path '*/Previews/*' -o \
      -path '*/MobileAsset/*' \
      \) -prune -o \( \
      -path '*/Restore/BuildManifest.plist' -o \
      -path '*/DeveloperDiskImages/*' -o \
      -path '*/CandidateDDIs/*' -o \
      -path '*/*_DDI/*' -o \
      -name '*.dmg' \
      \) -type f -print 2>/dev/null \
      | xargs rg -l "$pat" 2>/dev/null | wc -l | tr -d ' ')))
  done
  echo "$n"
}

{
  echo "HUNT_START	host_ddi_asset_hunt"
  echo "purpose	tools_vs_apple_input_and_source_vectors"
  echo "ts_utc	$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "target_product_type	$TARGET_PT"
  echo "target_identity	b520ap board=${TARGET_BOARD_DEC}(${TARGET_BOARD_HEX}) chip=${TARGET_CHIP_DEC}(${TARGET_CHIP_HEX})"
  echo "xcode_select	$(xcode-select -p 2>/dev/null || echo missing)"
  echo "xcode_version	$(xcodebuild -version 2>/dev/null | tr '\n' ' ')"
  echo ""

  # --- Source vector 1: alternate Xcode versions ---
  echo "SECTION	source_vector_alternate_xcode"
  XCODE_COUNT=0
  SRC_ALT_XCODE=no
  SRC_ALT_XCODE_DETAIL=""
  while IFS= read -r xcode_app; do
    [ -n "$xcode_app" ] || continue
    XCODE_COUNT=$((XCODE_COUNT + 1))
    is_beta=no
    [[ "$xcode_app" == *beta* ]] && is_beta=yes
    xb="$xcode_app/Contents/Developer/usr/bin/xcodebuild"
    xver="unknown"
    [ -x "$xb" ] && xver=$("$xb" -version 2>/dev/null | tr '\n' ' ')
    echo "xcode_app	$xcode_app	beta=$is_beta	version=$xver"
    ddi_dirs=$(find "$xcode_app" -maxdepth 6 -type d -name '*_DDI' 2>/dev/null | head -5)
    if [ -n "$ddi_dirs" ]; then
      echo "$ddi_dirs" | sed "s/^/xcode_ddi_dir\t$xcode_app\t/"
    else
      echo "xcode_ddi_dir	$xcode_app	none_under_maxdepth_6"
    fi
    hits=$(rg -l "AudioAccessory5,1|audioOS_DDI" "$xcode_app/Contents/Developer" 2>/dev/null | wc -l | tr -d ' ')
    echo "xcode_pattern_hits	$xcode_app	AudioAccessory5_1_or_audioOS_DDI=$hits"
    if [ "${hits:-0}" -gt 0 ]; then
      SRC_ALT_XCODE=yes
      SRC_ALT_XCODE_DETAIL="$xcode_app"
    fi
  done < <(find /Applications -maxdepth 1 -type d -name 'Xcode*.app' 2>/dev/null | sort)
  echo "xcode_install_count	$XCODE_COUNT"
  echo "source_vector	alternate_xcode	$SRC_ALT_XCODE	${SRC_ALT_XCODE_DETAIL:-no_extra_xcode_with_input}"
  echo ""

  # --- Source vector 2: Xcode Beta ---
  echo "SECTION	source_vector_xcode_beta"
  BETA_PATH="/Applications/Xcode-beta.app"
  if [ -d "$BETA_PATH" ]; then
    echo "xcode_beta_installed	yes	path=$BETA_PATH"
    xb="$BETA_PATH/Contents/Developer/usr/bin/xcodebuild"
    [ -x "$xb" ] && echo "xcode_beta_version	$("$xb" -version 2>/dev/null | tr '\n' ' ')"
    bhits=$(rg -l "AudioAccessory5,1|audioOS_DDI" "$BETA_PATH" 2>/dev/null | wc -l | tr -d ' ')
    echo "xcode_beta_pattern_hits	$bhits"
    SRC_XCODE_BETA=$([ "${bhits:-0}" -gt 0 ] && echo yes || echo installed_no_input)
  else
    echo "xcode_beta_installed	no	path=$BETA_PATH"
    SRC_XCODE_BETA=no
  fi
  echo "source_vector	xcode_beta	$SRC_XCODE_BETA"
  echo ""

  # --- Source vector 3: extra developer paths (this Mac) ---
  echo "SECTION	source_vector_extra_paths"
  SRC_EXTRA=no
  for root in "${EXTRA_SEARCH_ROOTS[@]}"; do
  for pat in "AudioAccessory5,1" audioOS_DDI b520ap B520AP; do
    c_raw=$(pattern_hits "$pat" "$root")
    c_ddi=$(ddi_relevant_hits "$pat" "$root")
    echo "extra_path_pattern	$root	$pat	hits_raw=$c_raw	hits_ddi_relevant=$c_ddi"
    if [ "${c_ddi:-0}" -gt 0 ]; then SRC_EXTRA=yes; fi
  done
  done
  echo "source_vector	extra_paths_ddi_relevant	$SRC_EXTRA"
  echo "note	extra_paths_raw_hits	may_include_simulator_assets — only hits_ddi_relevant counts"
  echo "note	other_mac	cannot_verify_locally — gleiche Hunt dort ausführen"
  echo "source_vector	other_mac	unverified_local"
  echo ""

  # --- Manifest scan (all reachable BuildManifest.plist) ---
  echo "SECTION	source_vector_manifest_scan"
  MANLIST="$LOGDIR/.manifest_list.txt"
  XCODE_ROOTS=()
  while IFS= read -r xa; do
    [ -n "$xa" ] && XCODE_ROOTS+=("$xa/Contents/Developer")
  done < <(find /Applications -maxdepth 1 -type d -name 'Xcode*.app' 2>/dev/null)
  collect_manifests "$MANLIST" "$DDI_ROOT" "$CANDIDATE_ROOT" "${XCODE_ROOTS[@]}"
  MANIFEST_COUNT=$(wc -l <"$MANLIST" | tr -d ' ')
  echo "manifest_files_scanned	$MANIFEST_COUNT"
  echo "note	candidate_dmg_innards	not_scanned — nur expandierte Bäume + Xcode Developer"

  SRC_TUPLE=no
  SRC_PRODUCT=no
  SRC_CANDIDATE_APPLE=no
  MATCH_PT=no
  if [ -x /usr/bin/perl ] && [ -f "$MANIFEST_SCAN" ] && [ "$MANIFEST_COUNT" -gt 0 ]; then
    while IFS= read -r mline; do
      echo "$mline"
      [[ "$mline" == *$'\t'tuple=yes* ]] && SRC_TUPLE=yes
      [[ "$mline" == *$'\t'product_match=yes* ]] && SRC_PRODUCT=yes
      [[ "$mline" == MANIFEST_MATCH*AudioAccessory5,1* ]] && MATCH_PT=exact
    done < <(perl "$MANIFEST_SCAN" "$TARGET_PT" "$TARGET_CHIP_HEX" "$TARGET_BOARD_HEX" $(cat "$MANLIST"))
  else
    echo "manifest_scan_skipped	reason=missing_perl_or_scanner_or_no_manifests"
  fi

  if [ "$SRC_TUPLE" = yes ] || [ "$SRC_PRODUCT" = yes ]; then
    if rg -q "^$DDI_ROOT|^$CANDIDATE_ROOT" "$MANLIST" 2>/dev/null; then
      SRC_CANDIDATE_APPLE=yes
    fi
  fi
  I_AUDIOOS_DIR=$(test -d "$DDI_ROOT/audioOS_DDI" && echo yes || echo no)
  I_PT=$(pattern_hits "AudioAccessory5,1" "$DDI_ROOT" "$CANDIDATE_ROOT")
  I_B520=$(pattern_hits 'b520ap|B520AP' "$DDI_ROOT" "$CANDIDATE_ROOT")

  echo "source_vector	manifest_tuple_0x22_0x8006	$SRC_TUPLE"
  echo "source_vector	manifest_product_AudioAccessory5_1	$SRC_PRODUCT"
  echo "source_vector	candidate_ddi_apple_on_host	$SRC_CANDIDATE_APPLE"
  echo ""

  # --- Toolchain (unchanged core) ---
  echo "SECTION	toolchain_paths"
  echo "path_coredevice	$COREDEVICE_BIN	exists=$(test -f "$COREDEVICE_BIN" && echo yes || echo no)"
  echo "path_devicectl	$(command -v devicectl 2>/dev/null || echo missing)"
  echo "path_ddi_root	$DDI_ROOT	exists=$(test -d "$DDI_ROOT" && echo yes || echo no)"
  echo "path_candidate_ddis	$CANDIDATE_ROOT	exists=$(test -d "$CANDIDATE_ROOT" && echo yes || echo no)"
  echo ""

  echo "SECTION	devicectl_manage_ddis"
  if xcrun devicectl manage ddis --help >/dev/null 2>&1; then
    echo "manage_ddis_cli	yes"
    echo "manage_ddis_note	update_accepts	--source-dir <candidate-dir>"
  else
    echo "manage_ddis_cli	no"
  fi
  echo ""

  echo "SECTION	installed_ddi_platforms"
  for d in "$DDI_ROOT"/*_DDI; do
    [ -d "$d" ] || continue
    base=$(basename "$d")
    ver=$(/usr/bin/plutil -extract Platform raw "$d/version.plist" 2>/dev/null || echo "?")
    build=$(/usr/bin/plutil -extract ProductBuildVersion raw "$d/version.plist" 2>/dev/null || echo "?")
    echo "ddi_installed	$base	platform=$ver	build=$build"
  done
  echo "input_audioOS_DDI_dir	$I_AUDIOOS_DIR"
  echo ""

  # --- VERDICT ---
  T_DEVICectl=$(yesno command -v devicectl)
  T_MANAGE=$(yesno xcrun devicectl manage ddis --help)
  T_COREDEVICE=$(test -f "$COREDEVICE_BIN" && echo yes || echo no)
  T_MANAGEHOST=$(strings "$COREDEVICE_BIN" 2>/dev/null | rg -q ManageHostDDIsProtocol && echo yes || echo no)
  T_DDI_ROOT=$(test -d "$DDI_ROOT" && echo yes || echo no)
  T_CANDIDATE=$(test -d "$CANDIDATE_ROOT" && echo yes || echo no)
  T_PREFERRED=$(xcrun devicectl list preferredDDI >/dev/null 2>&1 && echo yes || echo no)

  TOOLS_OK=no
  if [ "$T_DEVICectl" = yes ] && [ "$T_MANAGE" = yes ] && [ "$T_COREDEVICE" = yes ] \
     && [ "$T_MANAGEHOST" = yes ] && [ "$T_DDI_ROOT" = yes ] && [ "$T_CANDIDATE" = yes ] \
     && [ "$T_PREFERRED" = yes ]; then
    TOOLS_OK=yes
  fi

  APPLE_INPUT_OK=no
  if [ "$I_AUDIOOS_DIR" = yes ] || [ "${I_PT:-0}" -gt 0 ] || [ "$MATCH_PT" = exact ] \
     || [ "$SRC_TUPLE" = yes ] || [ "$SRC_PRODUCT" = yes ]; then
    APPLE_INPUT_OK=yes
  fi

  ANY_EXTERNAL_VECTOR=no
  for v in "$SRC_ALT_XCODE" "$SRC_XCODE_BETA"; do
    [ "$v" = yes ] || [ "$v" = installed_no_input ] && ANY_EXTERNAL_VECTOR=yes
  done
  [ "$SRC_TUPLE" = yes ] && ANY_EXTERNAL_VECTOR=yes

  echo "SECTION	VERDICT"
  echo "check	devicectl	$T_DEVICectl"
  echo "check	devicectl_manage_ddis	$T_MANAGE"
  echo "check	coredevice_manage_host_ddis	$T_MANAGEHOST"
  echo "check	audioOS_DDI_dir	$I_AUDIOOS_DIR"
  echo "check	host_AudioAccessory5_1_files	${I_PT:-0}"
  echo "check	host_manifest_tuple_0x22_0x8006	$SRC_TUPLE"
  echo "check	host_manifest_product_match	$SRC_PRODUCT"
  echo "source_vector_summary	alternate_xcode=$SRC_ALT_XCODE xcode_beta=$SRC_XCODE_BETA extra_paths_ddi=$SRC_EXTRA tuple_manifest=$SRC_TUPLE product_manifest=$SRC_PRODUCT"
  echo "tools_present	$TOOLS_OK"
  echo "apple_input_AudioAccessory5_1_on_host	$APPLE_INPUT_OK"

  if [ "$APPLE_INPUT_OK" = yes ]; then
    CONCLUSION_CODE="INPUT_FOUND_ON_HOST"
    CONCLUSION="Apple-Input für AudioAccessory5,1 auf diesem Host gefunden — DDI-Mount testen"
  elif [ "$TOOLS_OK" = yes ]; then
    CONCLUSION_CODE="TOOLS_OK_INPUT_MISSING"
    CONCLUSION="Werkzeug vorhanden, Apple-Input für AudioAccessory5,1 fehlt auf diesem Host"
  else
    CONCLUSION_CODE="TOOLS_AND_INPUT_MISSING"
    CONCLUSION="Weder vollständiges DDI-Werkzeug noch Apple-Input für AudioAccessory5,1"
  fi

  echo "CONCLUSION_CODE	$CONCLUSION_CODE"
  echo "CONCLUSION	$CONCLUSION"

  if [ "$APPLE_INPUT_OK" = no ]; then
    echo "HUNT_NEXT	Extern prüfen (dieselbe Hunt auf Zielsystem):"
    echo "HUNT_NEXT	  1) Xcode-Beta / neuere Xcode-Version"
    echo "HUNT_NEXT	  2) Anderer Mac mit DeveloperDiskImages / CandidateDDIs"
    echo "HUNT_NEXT	  3) Echtes Apple-Candidate-DDI (--source-dir für manage ddis update)"
    echo "HUNT_NEXT	  4) BuildManifest mit ApBoardID=0x22 + ApChipID=0x8006 oder $TARGET_PT"
    echo "HUNT_NEXT	Lokal bereits negativ: alternate_xcode=$SRC_ALT_XCODE xcode_beta=$SRC_XCODE_BETA extra_paths_ddi=$SRC_EXTRA manifest_tuple=$SRC_TUPLE"
  fi

  echo "HUNT_END	rc=0"
} | tee "$OUT"

rg '^(CONCLUSION_CODE|CONCLUSION|tools_present|apple_input_|check	|source_vector|HUNT_NEXT)' "$OUT" >"$VERDICT" 2>/dev/null || true

echo ""
echo "Log: $LOGDIR"
echo "Verdict: $VERDICT"
cat "$VERDICT"
