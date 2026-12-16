#!/usr/bin/env bash
# CI: turn the Windows zip into an NSIS installer.
#   package-nsis.sh <zip> <out-dir>
# <zip> is qwertyengine-<version>-windows-x64.zip from package-windows.sh. Needs
# makensis (NSIS 3.08 or newer). Writes <out-dir>/qwertyengine-<version>-windows-x64-setup.exe.
#
# build.yml runs it unsigned, to prove the installer builds and installs.
# release.yml (sign-windows.sh) runs it again on the signed zip with SIGN_SCRIPT
# set: makensis then calls that script on the uninstaller and on the finished
# installer, so both carry the release signature.
set -euo pipefail
zip=$(realpath "${1:?zip}")
mkdir -p "${2:?out dir}"
out=$(realpath "$2")
root=$(cd "$(dirname "$0")/../.." && pwd)
cd "$root"
version=$(scripts/ci/version.sh)
command -v makensis >/dev/null || { echo "makensis is not installed" >&2; exit 1; }

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
unzip -q "$zip" -d "$work"
name=$(basename "$zip" .zip)
src=$work/$name
for f in QwertyEngine.exe LICENSE.txt; do
  [[ -f $src/$f ]] || { echo "no $f in $zip" >&2; exit 1; }
done

# The uninstaller deletes exactly what the installer wrote: every file, then
# every folder, deepest first.
filelist=$work/files.nsh
# shellcheck disable=SC2016 # $INSTDIR is an NSIS variable, written literally
{
  (cd "$src" && find . -type f | sort) | while IFS= read -r f; do
    f=${f#./}
    printf 'Delete "$INSTDIR\\%s"\n' "${f//\//\\}"
  done
  (cd "$src" && find . -mindepth 1 -type d | sort -r) | while IFS= read -r d; do
    d=${d#./}
    printf 'RMDir "$INSTDIR\\%s"\n' "${d//\//\\}"
  done
} > "$filelist"

defines=(
  "-DVERSION=$version"
  "-DSRCDIR=$src"
  "-DOUTFILE=$out/$name-setup.exe"
  "-DFILELIST=$filelist"
  "-DICON=$root/resources/qwertyengine.ico"
)
if [[ -n ${SIGN_SCRIPT:-} ]]; then
  defines+=("-DSIGN_SCRIPT=$(realpath "$SIGN_SCRIPT")")
fi
makensis -V3 -WX "${defines[@]}" packaging/windows/qwertyengine.nsi
ls -la "$out"
