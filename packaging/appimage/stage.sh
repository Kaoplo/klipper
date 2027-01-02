#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
private="$repo/build/private"
prefix="$private/prefix"
tools="$repo/build/appimage/tools"
appdir=$(realpath -m "${1:?Supply a new AppDir path}")
[[ ! -e $appdir ]] || { echo "AppDir already exists: $appdir" >&2; exit 1; }
usr="$appdir/usr"
cmake --install "$private/klipper-build" --prefix "$usr"
mkdir -p "$usr/lib/obs-modules/core" "$usr/share/obs/obs-modules/core" "$usr/share/licenses/klipper"
cp "$prefix/bin/ffmpeg" "$usr/bin/"
cp -a "$prefix/lib"/libobs{,-opengl}.so* "$usr/lib/"
cp -a "$prefix/share/obs/libobs" "$usr/share/obs/"
for module in linux-capture linux-pipewire linux-pulseaudio obs-ffmpeg obs-nvenc obs-x264; do
    cp "$prefix/lib/obs-modules/core/$module.so" "$usr/lib/obs-modules/core/"
    cp -a "$prefix/share/obs/obs-modules/core/$module" "$usr/share/obs/obs-modules/core/"
done
cp -r "$repo"/{LICENSE,LICENSES,THIRD_PARTY_NOTICES.md} "$usr/share/licenses/klipper/"
# Restrict Qt discovery to client plugins. A desktop installation can also
# contain unrelated KDE codecs, compositor plugins and platform themes.
qt=$("${QMAKE:-qmake6}" -query QT_INSTALL_PLUGINS)
cd "$qt"
shopt -s nullglob
plugins=(platforms/libq{offscreen,xcb}.so platforms/libqwayland*.so
         wayland-{decoration,graphics-integration}-client/*.so
         wayland-shell-integration/*xdg-shell*.so xcbglintegrations/*.so
         imageformats/libq{gif,ico,jpeg}.so platforminputcontexts/lib{compose,ibus}*.so)
args=()
for plugin in "${plugins[@]}"; do
    install -Dm755 "$plugin" "$usr/plugins/$plugin"
    args+=(--deploy-deps-only "$usr/plugins/$plugin")
done
cd "$repo"
printf '[Paths]\nPrefix=..\nPlugins=plugins\n' > "$usr/bin/qt.conf"
export LD_LIBRARY_PATH="$prefix/lib"
export NO_STRIP=1
"$tools/linuxdeploy/squashfs-root/AppRun" --appdir "$appdir" \
    --deploy-deps-only "$usr/lib/obs-modules/core" "${args[@]}" \
    --custom-apprun "$here/AppRun"
# Keep VA-API available on desktops without the client libraries. The host
# pair can be newer and use a different driver directory than our builder.
mkdir "$usr/lib/va-fallback"
mv "$usr/lib"/libva{,-drm}.so.2 "$usr/lib/va-fallback/"
ln -sf hu.pawz.klipper.png "$appdir/.DirIcon"
