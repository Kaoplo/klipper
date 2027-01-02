#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
# Distribution needs Ubuntu package ownership and the source-built runtime.
# Enter the builder before touching the native AppDir or its build lock.
if [[ ${1:-} == --distribution && ! -x /opt/klipper-runtime/runtime-x86_64 ]]; then
    command -v docker >/dev/null || {
        echo "Distribution builds require Docker with BuildKit. See docs/redistribution.md." >&2
        exit 1
    }
    output="$repo/build/ubuntu"
    mkdir -p "$output"
    echo "Building the AppImage and corresponding source in the Ubuntu Docker builder..."
    iidfile=$(mktemp)
    trap 'rm -f -- "$iidfile"' EXIT
    docker build --progress=plain --iidfile "$iidfile" "$here"
    image=$(cat "$iidfile")
    docker run --rm --user "$(id -u):$(id -g)" --tmpfs /tmp:exec \
        -e JOBS -e KLIPPER_BUILD_NUMBER \
        -v "$repo:/work:ro" -v "$output:/work/build" \
        "$image" packaging/appimage/build.sh --distribution
    echo "Verified distribution on host: $output/appimage/dist/distribution"
    printf 'Source archive: %s\n' "$output"/appimage/dist/distribution/*-corresponding-source.tar.xz
    exit 0
fi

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
build_application() {
    "$common/build-klipper.sh"
    "$common/verify-private.sh"
}

case "${1:-}" in
    --distribution)
        distribution=true
        "${collect[@]}" snapshot "$temp/source/klipper"
        if [[ ${KLIPPER_PRIVATE_CACHE_HIT:-false} == true ]]; then
            build_application
        else
            "$common/build-private.sh"
        fi
        ;;
    '') "$common/build-private.sh" ;;
    --reuse-private) build_application ;;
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
    mkdir -p "$(dirname "$dest")"
    if [[ -e $dest ]]; then
        [[ -f $dest/SHA256SUMS && ! -L $dest ]] || exit 1
        mv "$dest" "$temp/old-release"
    fi
    mv -T "$temp/release" "$dest"
    echo "Verified distribution: $dest"
else
    "$here/package.sh"
fi
