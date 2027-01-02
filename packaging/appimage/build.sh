#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
common="$repo/packaging/common"
tools="$repo/build/appimage/tools"
target="$repo/build/Klipper.AppDir"
mkdir -p "$tools"
exec 9>"$tools/build.lock"
flock -n 9 || { echo "Another AppDir build is running." >&2; exit 1; }

temp=$(mktemp -d "$repo/build/appimage/stage.XXXXXXXX")
trap 'rm -rf -- "$temp"' EXIT
collect=(python3 "$common/redistribution.py")
distribution=false
case "${1:-}" in
    --distribution)
        distribution=true
        "${collect[@]}" snapshot "$temp/source/klipper"
        "$common/build-private.sh"
        ;;
    '') "$common/build-private.sh" ;;
    --reuse-private)
        "$common/build-klipper.sh"
        "$common/verify-private.sh"
        ;;
    *) echo "Usage: $0 [--reuse-private | --distribution]" >&2; exit 2 ;;
esac

checksum=c20cd71e3a4e3b80c3483cef793cda3f4e990aca14014d23c544ca3ce1270b4d
archive="$tools/linuxdeploy.AppImage"
if [[ ! -f $archive ]]; then
    curl -fL --retry 3 --proto '=https' -o "$archive.part" \
        https://github.com/linuxdeploy/linuxdeploy/releases/download/1-alpha-20251107-1/linuxdeploy-x86_64.AppImage
    echo "$checksum  $archive.part" | sha256sum --check
    mv "$archive.part" "$archive"
fi
echo "$checksum  $archive" | sha256sum --check
chmod +x "$archive"
mkdir -p "$tools/linuxdeploy"
(cd "$tools/linuxdeploy" && "$archive" --appimage-extract >/dev/null)

# Publish only a verified tree. Leave the previous build usable on failure.
"$here/stage.sh" "$temp/AppDir"
if $distribution; then
    "${collect[@]}" snapshot "$temp/current"
    diff -qr "$temp/source/klipper" "$temp/current"
    "${collect[@]}" prepare "$temp/AppDir" "$temp/source"
fi
"$here/verify.sh" "$temp/AppDir"
if [[ -e $target ]]; then
    [[ -f $target/usr/bin/klipper-gui && ! -L $target ]] || { echo "Unexpected directory: $target" >&2; exit 1; }
    mv "$target" "$temp/previous"
fi
if ! mv -T "$temp/AppDir" "$target"; then
    if [[ -d $temp/previous ]]; then
        trap - EXIT
        mv "$temp/previous" "$target"
    fi
    exit 1
fi
echo "Ready: $target/AppRun"
if $distribution; then
    "$here/package.sh" "$temp/release"
    "${collect[@]}" finish "$temp/source" "$temp/release"
    "$here/verify-distribution.sh" "$temp/release"
    dest="$repo/build/appimage/dist/distribution"
    if [[ -e $dest ]]; then
        [[ -f $dest/SHA256SUMS && ! -L $dest ]] || exit 1
        mv "$dest" "$temp/old-release"
    fi
    mv -T "$temp/release" "$dest"
    echo "Verified distribution: $dest"
else
    "$here/package.sh"
fi
