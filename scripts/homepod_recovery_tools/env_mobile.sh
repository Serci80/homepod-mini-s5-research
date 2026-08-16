#!/usr/bin/env bash
# Activate HomePod USB tooling (pymobiledevice3).
# Usage (bash oder zsh):
#   source tools/env_mobile.sh
#
# Absoluter Fallback: Repo-venv unter HomePod_Recovery_Research/.venv_mobile

# Resolve this script's directory (bash + zsh)
if [ -n "${BASH_SOURCE[0]:-}" ]; then
  _ENV_MOBILE_SRC="${BASH_SOURCE[0]}"
elif [ -n "${ZSH_VERSION:-}" ]; then
  # zsh: %x = sourced file path when sourced
  # shellcheck disable=SC2296
  _ENV_MOBILE_SRC="${(%):-%x}"
else
  _ENV_MOBILE_SRC="$0"
fi

_ENV_MOBILE_DIR="$(cd "$(dirname "$_ENV_MOBILE_SRC")" && pwd)"
ROOT="$(cd "$_ENV_MOBILE_DIR/.." && pwd)"
VENV="$ROOT/.venv_mobile"

# Hard fallback if resolution somehow left the repo
if [ ! -f "$VENV/bin/activate" ]; then
  VENV="/Users/<USER>/Desktop/HomePod_Recovery_Research/.venv_mobile"
  ROOT="/Users/<USER>/Desktop/HomePod_Recovery_Research"
fi

if [ ! -f "$VENV/bin/activate" ]; then
  echo "error: venv not found at $VENV" >&2
  echo "expected: "/Users/<USER>/Desktop/HomePod_Recovery_Research/.venv_mobile"" >&2
  unset _ENV_MOBILE_SRC _ENV_MOBILE_DIR
  return 1 2>/dev/null || exit 1
fi

# shellcheck source=/dev/null
source "$VENV/bin/activate"
export PATH="$VENV/bin:$PATH"

echo "ROOT=$ROOT"
echo "python: $(command -v python3) ($(python3 -V 2>&1))"
echo "pymobiledevice3: $(command -v pymobiledevice3)"
pymobiledevice3 version 2>/dev/null | tail -1

unset _ENV_MOBILE_SRC _ENV_MOBILE_DIR
