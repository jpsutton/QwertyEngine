#!/usr/bin/env bash
# CI (build): turn a configured and built tree into an AppImage.
#   package-linux.sh <build-dir> <out-dir>
# Needs QT_ROOT_DIR (set by install-qt-action). Writes
# <out-dir>/qwertyengine-<version>-<arch>.AppImage, <arch> being x86_64 or aarch64.
set -euo pipefail
build=$(realpath "${1:?build dir}")
out=$(realpath -m "${2:?out dir}")
: "${QT_ROOT_DIR:?QT_ROOT_DIR is not set}"
cd "$(dirname "$0")/../.."
version=$(scripts/ci/version.sh)
arch=$(uname -m)
mkdir -p "$out"

appdir=$build/AppDir
rm -rf "$appdir"
DESTDIR=$appdir cmake --install "$build" --prefix /usr

tools=$build/linuxdeploy
mkdir -p "$tools"
base=https://github.com/linuxdeploy
curl -fsSL -o "$tools/linuxdeploy" "$base/linuxdeploy/releases/download/continuous/linuxdeploy-$arch.AppImage"
curl -fsSL -o "$tools/linuxdeploy-plugin-qt" \
  "$base/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-$arch.AppImage"
chmod +x "$tools"/*

# No FUSE on the runner: the tools run by extracting themselves.
export APPIMAGE_EXTRACT_AND_RUN=1
export PATH=$tools:$PATH
export QMAKE=$QT_ROOT_DIR/bin/qmake
# svg: the SVG icon engine and image plugin, which nothing links directly.
export EXTRA_QT_MODULES="svg"
# Platform plugins besides xcb: native Wayland (libqwayland.so from Qt 6.10 on,
# libqwayland-generic/-egl.so before), and offscreen, which headless runs use.
# waylandcompositor makes the Qt plugin also deploy the Wayland shell, decoration
# and graphics integration plugins the Wayland platform plugin loads.
platforms=()
for plugin in libqwayland.so libqwayland-generic.so libqwayland-egl.so libqoffscreen.so; do
  [[ -f $QT_ROOT_DIR/plugins/platforms/$plugin ]] && platforms+=("$plugin")
done
EXTRA_PLATFORM_PLUGINS=$(IFS=';'; echo "${platforms[*]}")
export EXTRA_PLATFORM_PLUGINS
if [[ $EXTRA_PLATFORM_PLUGINS == *wayland* ]]; then
  EXTRA_QT_MODULES="$EXTRA_QT_MODULES;waylandcompositor"
fi
export LDAI_OUTPUT=$out/qwertyengine-$version-$arch.AppImage

linuxdeploy --appdir "$appdir" --plugin qt --output appimage
find "$appdir" -path '*/plugins/*' -name '*.so' | sed "s|$appdir/||" | sort
for plugin in libqxcb.so libqoffscreen.so; do
  [[ -f $appdir/usr/plugins/platforms/$plugin ]] || { echo "the AppImage has no $plugin" >&2; exit 1; }
done
if [[ $EXTRA_PLATFORM_PLUGINS == *wayland* ]] && ! compgen -G "$appdir/usr/plugins/wayland-shell-integration/*.so" >/dev/null; then
  echo "the AppImage has the Wayland platform plugin but no shell integration" >&2
  exit 1
fi
ls -la "$out"
