#!/usr/bin/env bash
# Run as a non-root desktop user after APT installs the package.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
cd "$tmp"
export HOME="$tmp"
export XDG_CONFIG_HOME="$tmp/config" XDG_DATA_HOME="$tmp/data"
export XDG_CACHE_HOME="$tmp/cache" XDG_STATE_HOME="$tmp/state"
export LIBGL_ALWAYS_SOFTWARE=1 LUNORYX_AUDIO_NULL=1
export SDL_VIDEODRIVER=x11
[[ $(command -v amiryx-studio) == /usr/bin/amiryx-studio ]]
test -r /usr/share/icons/hicolor/512x512/apps/amiryx-studio.png
desktop-file-validate /usr/share/applications/amiryx-studio.desktop
timeout 35s xvfb-run -a bash -euc '
  amiryx-studio >startup.log 2>&1 &
  pid=$!
  trap "kill \"\$pid\" 2>/dev/null || true; wait \"\$pid\" 2>/dev/null || true" EXIT
  if ! window=$(timeout 25s xdotool search --sync --limit 1 --all --onlyvisible --pid "$pid" --name "^Amiryx Studio "); then
    cat startup.log >&2
    exit 1
  fi
  kill -0 "$pid"
  xdotool getwindowname "$window"
'
echo "PASS: installed desktop command and visible editor window"
