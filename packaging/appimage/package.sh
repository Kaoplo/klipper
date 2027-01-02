#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
build="$here/../../build"
appdir="$build/Klipper.AppDir"
tools="$build/appimage/tools"
dist="$build/appimage/dist"
mkdir -p "$tools" "$dist"
exec 8>"$tools/package.lock"
flock -n 8 || { echo "Another AppImage build is running." >&2; exit 1; }

fetch() {
    local file="$tools/$1" checksum=$2 url=$3
    if [[ ! -f $file ]]; then
        curl -fL --retry 3 --proto '=https' -o "$file.part" "$url"
        echo "$checksum  $file.part" | sha256sum --check
        mv "$file.part" "$file"
    fi
    echo "$checksum  $file" | sha256sum --check
}

fetch appimagetool-1.9.1 ed4ce84f0d9caff66f50bcca6ff6f35aae54ce8135408b3fa33abfc3cb384eb0 \
    https://github.com/AppImage/appimagetool/releases/download/1.9.1/appimagetool-x86_64.AppImage
fetch runtime-20251108 2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d \
    https://github.com/AppImage/type2-runtime/releases/download/20251108/runtime-x86_64
chmod +x "$tools/appimagetool-1.9.1"

# appimagetool can rewrite desktop assets. Work on a private copy.
temp=$(mktemp -d "$build/appimage/package.XXXXXXXX")
trap 'rm -rf -- "$temp"' EXIT
cp -a --reflink=auto "$appdir" "$temp/AppDir"
# Use the version compiled into this AppDir even if the checkout has changed.
info=$(QT_QPA_PLATFORM=offscreen timeout 15 "$temp/AppDir/AppRun" --check-runtime)
[[ $info =~ ^klipper\ ([0-9]+\.[0-9]+\.[0-9]+)\  ]] || { echo "Missing Klipper version" >&2; exit 1; }
version=${BASH_REMATCH[1]}
name="Klipper-$version-x86_64.AppImage"
cd "$temp"
ARCH=x86_64 VERSION="$version" "$tools/appimagetool-1.9.1" --appimage-extract-and-run \
    --runtime-file "$tools/runtime-20251108" --comp zstd --no-appstream AppDir "$name"
chmod +x "$name"
sha256sum "$name" > "$name.sha256"
"$here/verify.sh" "$temp/$name"
mv -f "$name" "$name.sha256" "$dist/"
echo "Ready: $(realpath "$dist/$name")"
