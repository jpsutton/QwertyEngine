#!/usr/bin/env bash
# CI (build): check that an installed or unpacked app starts.
#   smoke-linux.sh <command...>
# Runs the command with --version, then starts it headless with an empty home
# (so it shows its first-run window) and checks that it is still running after a
# few seconds, which means Qt loaded its platform plugin and the window opened.
set -euo pipefail
# The runner has no display; the app builds its QApplication before it reads --version.
export QT_QPA_PLATFORM=offscreen
"$@" --version
home=$(mktemp -d)
trap 'rm -rf "$home"' EXIT
status=0
HOME=$home XDG_DATA_HOME=$home/data XDG_CONFIG_HOME=$home/config \
  timeout 8 "$@" || status=$?
# timeout exits with 124 when it had to stop a program that was still running.
if [[ $status -ne 124 ]]; then
  echo "expected the app to keep running, but it exited with status $status" >&2
  exit 1
fi
echo "started and kept running"
