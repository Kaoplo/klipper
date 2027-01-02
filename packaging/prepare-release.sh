#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail

version=${1:?Expected the configured version}
downloads=$(realpath -e "${2:?Expected the artifact directory}")
assets=$(realpath -m "${3:?Expected the release directory}")
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+(-(alpha|beta|rc)\.[1-9][0-9]*)?$ && $GITHUB_REF_NAME == "v$version" ]] ||
    { echo "Unexpected release tag for $version" >&2; exit 1; }

prefix="Klipper-$version"
image="$prefix-x86_64.AppImage"
inventory="$prefix-dependencies.txt"
source="$prefix-corresponding-source.tar.xz"
native=klipper-linux-x86_64

cd "$downloads"
# The AppImage job already checked the embedded inventory and internal sources.
# Verify the downloaded bytes again without executing any of the artifacts.
for file in "$image" "$image.sha256" "$inventory" "$source"; do
    if [[ ! -s $file ]] || ! grep -Fxq "$(sha256sum "$file")" SHA256SUMS; then
        echo "Missing or mismatched $file" >&2
        exit 1
    fi
done
grep -Fxq "$(sha256sum "$image")" "$image.sha256"
grep -Fxq "$(sha256sum "$source")" corresponding-source.sha256
grep -Fxq "Commit $GITHUB_SHA" "$inventory"
tar -tJf "$source" "$prefix/BUILD.md" "$prefix/klipper/CMakeLists.txt" "$prefix/SHA256SUMS"
tar -tzf "$native.tar.gz" "$native/bin/klipper-gui" "$native/build-packages.txt" "$native/THIRD_PARTY_NOTICES.md"
tar -tzf "$native-corresponding-source.tar.gz" klipper-native-source/{BUILD.md,PROVENANCE.txt,klipper/CMakeLists.txt}

# Refuse to mix stale assets into a new release. Regenerate checksums after renaming.
mkdir "$assets"
cp "$image" "$image.sha256" "$inventory" "$assets/"
cp "$source" "$assets/$prefix-appimage-source.tar.xz"
cp "$native.tar.gz" "$assets/$prefix-linux-arch-x86_64.tar.gz"
cp "$native-corresponding-source.tar.gz" "$assets/$prefix-linux-arch-source.tar.gz"
cd "$assets"
sha256sum Klipper-* > SHA256SUMS
sha256sum --check --strict SHA256SUMS
