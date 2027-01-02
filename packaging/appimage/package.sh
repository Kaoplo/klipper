#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
build="$here/../../build"
appdir="$build/Klipper.AppDir"
tools="$build/appimage/tools"
dist=${1:-"$build/appimage/dist"}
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
chmod +x "$tools/appimagetool-1.9.1"

# appimagetool can rewrite desktop assets. Work on a private copy.
temp=$(mktemp -d "$build/appimage/package.XXXXXXXX")
trap 'rm -rf -- "$temp"' EXIT
runtime=/opt/klipper-runtime
if [[ ! -d $runtime ]]; then
    # Native packaging uses the same isolated Alpine stage as the Ubuntu builder.
    runtime="$temp/runtime"
    docker build --target runtime --output "type=local,dest=$runtime" "$here"
fi
(cd "$runtime" && sha256sum --strict --check SHA256SUMS)
(cd "$here" && sha256sum Dockerfile && cd runtime && sha256sum runtime.tsv libraries.sh build.sh) |
    diff -u "$runtime/recipe.sha256" - || { echo "Rebuild the Klipper Docker image." >&2; exit 1; }
cp -a --reflink=auto "$appdir" "$temp/AppDir"
# Use the version compiled into this AppDir even if the checkout has changed.
info=$(QT_QPA_PLATFORM=offscreen timeout 15 "$temp/AppDir/AppRun" --check-runtime)
[[ $info =~ ^klipper\ ([0-9]+\.[0-9]+\.[0-9]+(-(alpha|beta|rc)\.[1-9][0-9]*)?)\  ]] || { echo "Missing Klipper version" >&2; exit 1; }
version=${BASH_REMATCH[1]}
name="Klipper-$version-x86_64.AppImage"
cd "$temp"
ARCH=x86_64 VERSION="$version" "$tools/appimagetool-1.9.1" --appimage-extract-and-run \
    --runtime-file "$runtime/runtime-x86_64" --comp zstd --no-appstream AppDir "$name"
python3 "$here/runtime/verify.py" "$name" "$(sha256sum < "$runtime/runtime-x86_64" | cut -d' ' -f1)"
chmod +x "$name"
sha256sum "$name" > "$name.sha256"
"$here/verify.sh" "$temp/$name"
mv -f "$name" "$name.sha256" "$dist/"
echo "Ready: $(realpath "$dist/$name")"
