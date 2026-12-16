#!/usr/bin/env bash
# Static checks that need no build: shell scripts, the desktop entry, the
# AppStream metadata and the version. CI runs this on every pull request.
set -uo pipefail
cd "$(dirname "$0")/../.." || exit 1
failures=0
check() {
  local label=$1 out
  shift
  if ! out=$("$@" 2>&1); then
    echo "FAIL $label"
    printf '    %s\n' "${out//$'\n'/$'\n'    }"
    failures=$((failures + 1))
  else
    echo "ok   $label"
  fi
}

# The version lives in CMakeLists.txt; the packaging files that repeat it must agree.
# shellcheck disable=SC2317,SC2329 # called through check()
versions_agree() {
  local version
  version=$(scripts/ci/version.sh) || return 1
  grep -q "<release version=\"$version\"" flatpak/io.github.jpsutton.QwertyEngine.metainfo.xml \
    || { echo "metainfo has no <release version=\"$version\">"; return 1; }
  grep -q "^pkgver=$version$" packaging/arch/PKGBUILD \
    || { echo "PKGBUILD pkgver is not $version"; return 1; }
}

for f in $(git ls-files '*.sh'); do
  check "bash -n $f" bash -n "$f"
  check "shellcheck $f" shellcheck -x "$f"
done
for f in $(git ls-files '*.desktop'); do
  check "desktop-file-validate $f" desktop-file-validate "$f"
done
for f in $(git ls-files '*.metainfo.xml'); do
  check "appstreamcli validate $f" appstreamcli validate --no-net --explain "$f"
done
check "version" scripts/ci/version.sh
check "versions agree" versions_agree
exit $((failures > 0))
