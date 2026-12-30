#!/usr/bin/env bash
# CI (build): build, test and package a .deb against the distribution's own Qt.
#   package-deb.sh <out-dir>
# Runs on Ubuntu 26.04 (the ubuntu-26.04 runner) as a user that can sudo. Writes
# <out-dir>/qwertyengine_<version>_<arch>.deb. Dependencies are computed from the
# built binary (dpkg-shlibdeps), plus the Qt plugins nothing links directly.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
cd "$root"
mkdir -p "${1:?out dir}"
out=$(realpath "$1")
version=$(scripts/ci/version.sh)
arch=$(dpkg --print-architecture)

sudo apt-get update >/dev/null
sudo apt-get install -y --no-install-recommends build-essential cmake ninja-build \
  qt6-base-dev qt6-multimedia-dev libqt6svg6 qt6-qpa-plugins dpkg-dev file >/dev/null

cmake -S . -B build-deb -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_COMPILE_WARNING_AS_ERROR=ON
cmake --build build-deb
# On failure, run the failed tests again verbosely: ctest's summary hides a
# test that exits without output (a crash, an abort).
QT_QPA_PLATFORM=offscreen ctest --test-dir build-deb --output-on-failure \
  || { QT_QPA_PLATFORM=offscreen ctest --test-dir build-deb --rerun-failed -VV; exit 1; }
# Without Qt Multimedia the build succeeds but the videos would not play.
ldd build-deb/qwertyengine | grep -q libQt6Multimedia \
  || { echo "built without Qt Multimedia; the .deb would have no videos" >&2; exit 1; }

pkg=$root/build-deb/pkg
rm -rf "$pkg"
DESTDIR=$pkg cmake --install build-deb
install -Dm644 README.md "$pkg/usr/share/doc/qwertyengine/README.md"
mkdir -p "$pkg/DEBIAN"

# dpkg-shlibdeps wants a debian/control to run against.
shl=$root/build-deb/shlibs
rm -rf "$shl"
mkdir -p "$shl/debian"
cat > "$shl/debian/control" <<EOF
Source: qwertyengine
Section: games
Priority: optional
Maintainer: Jared Sutton <jpsutton@protonmail.com>

Package: qwertyengine
Architecture: any
Description: x
EOF
(cd "$shl" && dpkg-shlibdeps -O -e"$pkg/usr/bin/qwertyengine") > "$shl/substvars"
shlibs=$(sed -n 's/^shlibs:Depends=//p' "$shl/substvars")
[[ -n $shlibs ]] || { echo "dpkg-shlibdeps found no dependencies" >&2; exit 1; }

size=$(du -sk --exclude=DEBIAN "$pkg" | cut -f1)
cat > "$pkg/DEBIAN/control" <<EOF
Package: qwertyengine
Version: $version
Section: games
Priority: optional
Architecture: $arch
Maintainer: Jared Sutton <jpsutton@protonmail.com>
Installed-Size: $size
Depends: $shlibs, libqt6svg6, qt6-qpa-plugins, hicolor-icon-theme
Homepage: https://github.com/jpsutton/QwertyEngine
Description: Typing-tutor engine for classic typing courseware, in Qt 6
 QwertyEngine runs the lessons, games and videos of classic typing courseware
 from a copy of the game's own data files. It ships no game data.
EOF
cat "$pkg/DEBIAN/control"

find "$pkg" -type d -exec chmod 755 {} +
dpkg-deb --root-owner-group --build "$pkg" "$out/qwertyengine_${version}_${arch}.deb"
dpkg-deb --info "$out/qwertyengine_${version}_${arch}.deb"
dpkg-deb --contents "$out/qwertyengine_${version}_${arch}.deb"
ls -la "$out"
