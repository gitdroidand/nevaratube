#!/usr/bin/env bash
# Builds a relocatable bundle: dist/NevaraTube-<ver>-linux-x86_64.tar.xz
# Contains the binary, the Qt libraries/plugins/QML modules it needs and a launcher script.
# yt-dlp and ffmpeg are NOT bundled on Linux: install them with your package manager.
set -euo pipefail
BUILD="${1:-build}"
VER="1.0.0"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$ROOT/dist/NevaraTube"
rm -rf "$ROOT/dist"; mkdir -p "$OUT/bin" "$OUT/lib" "$OUT/plugins" "$OUT/qml"

cp "$ROOT/$BUILD/nevatube" "$OUT/bin/"
strip "$OUT/bin/nevatube" || true

QMAKE="$(command -v qmake6 || command -v qmake)"
QT_PLUGINS="$("$QMAKE" -query QT_INSTALL_PLUGINS)"
QT_QML="$("$QMAKE" -query QT_INSTALL_QML)"

# Qt plugins
for p in platforms imageformats xcbglintegrations platforminputcontexts iconengines tls wayland-decoration-client wayland-graphics-integration-client wayland-shell-integration; do
  [ -d "$QT_PLUGINS/$p" ] && cp -r "$QT_PLUGINS/$p" "$OUT/plugins/"
done
# QML modules used by the UI
for m in QtQml QtQuick Qt; do [ -d "$QT_QML/$m" ] && cp -r "$QT_QML/$m" "$OUT/qml/"; done
# drop things we never import
rm -rf "$OUT/qml/QtQuick/Controls/"{Material,Universal,Fusion,Imagine,FluentWinUI3,iOS,macOS,Windows} \
       "$OUT/qml/QtQuick/NativeStyle" "$OUT/qml/QtQuick/Scene2D" "$OUT/qml/QtQuick/Scene3D" "$OUT/qml/QtQuick/LocalStorage" \
       "$OUT/qml/QtQuick/XmlListModel" "$OUT/qml/QtQuick/Particles" "$OUT/qml/QtQuick/VirtualKeyboard" 2>/dev/null || true

# shared libraries (everything except glibc/graphics drivers)
collect() { ldd "$1" 2>/dev/null | awk '/=> \//{print $3}'; }
SKIP='/(libc|libm|libdl|libpthread|librt|libresolv|libutil|ld-linux[^/]*|libGL|libEGL|libGLX|libGLdispatch|libOpenGL|libdrm|libX11|libxcb|libXau|libXdmcp|libgbm|libwayland-[a-z-]+)\.so'
{ collect "$OUT/bin/nevatube"
  find "$OUT/plugins" "$OUT/qml" -name '*.so*' -print0 | while IFS= read -r -d '' f; do collect "$f"; done
} | sort -u | grep -Ev "$SKIP" | while read -r lib; do cp --update=none -L "$lib" "$OUT/lib/"; done

cat > "$OUT/nevatube.sh" <<'LAUNCH'
#!/usr/bin/env sh
HERE="$(cd "$(dirname "$(readlink -f "$0")")" && pwd)"
export LD_LIBRARY_PATH="$HERE/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="$HERE/plugins"
export QML_IMPORT_PATH="$HERE/qml"
export QML2_IMPORT_PATH="$HERE/qml"
exec "$HERE/bin/nevatube" "$@"
LAUNCH
chmod +x "$OUT/nevatube.sh"
cp "$ROOT/packaging/nevatube.desktop" "$ROOT/packaging/nevatube.svg" "$ROOT/packaging/nevatube.png" "$ROOT/LICENSE" "$ROOT/README.md" "$OUT/"

( cd "$ROOT/dist" && tar -cJf "NevaraTube-$VER-linux-x86_64.tar.xz" NevaraTube )
du -sh "$OUT" "$ROOT/dist/"*.tar.xz
