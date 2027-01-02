#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
cd "${1:-$here/../../build/appimage/dist/distribution}"
images=(Klipper-*-x86_64.AppImage)
[[ ${#images[@]} == 1 && -x ${images[0]} ]]
image=$PWD/${images[0]}
prefix=${images[0]%-x86_64.AppImage}
inventory=$PWD/$prefix-dependencies.txt
archive=$PWD/$prefix-corresponding-source.tar.xz
sha256sum --check --strict SHA256SUMS
for file in "$image" "$image.sha256" "$archive" "$inventory"; do
    [[ -s $file ]]
    grep -Fxq "$(sha256sum "${file##*/}")" SHA256SUMS
done
sha256sum --check "$image.sha256"
temp=$(mktemp -d)
trap 'rm -rf -- "$temp"' EXIT
cd "$temp"
tar -xJf "$archive"
(cd "$prefix" && sha256sum --check --strict --quiet SHA256SUMS)
runtime="$prefix/runtime"
sha=$(awk '/^Runtime SHA256 /{print $3}' "$inventory")
python3 "$here/runtime/verify.py" "$image" "$sha"
grep -Fxq "$sha  runtime-x86_64" "$runtime/SHA256SUMS"
for name in recipe.sha256 alpine-packages.txt link.map; do
    (cd "$runtime" && grep -Fxq "$(sha256sum "$name")" SHA256SUMS)
done
while read -r name _ digest _; do
    echo "$digest  $runtime/$name" | sha256sum --check --quiet
done < "$prefix/klipper/packaging/appimage/runtime/runtime.tsv"
"$image" --appimage-extract >/dev/null
root=squashfs-root/usr/share/licenses/klipper
diff -r "$prefix/licenses" "$root"
cmp "$root/DEPENDENCIES.txt" "$inventory"
for file in "$prefix"/{BUILD.md,obs-options.txt,build-packages.txt,klipper/CMakeLists.txt,runtime/runtime.tar.gz} \
            "$prefix"/klipper/build/private/downloads/{obs.tar.gz,x264.tar.gz,ffmpeg-*.tar.xz,obs-plugins.cmake} \
            "$root"/{LICENSE,THIRD_PARTY_NOTICES.md,components/obs-COPYING,components/runtime-LICENSE} \
            "$root"/components/{obs-deps-libcaption-LICENSE.txt,obs-libobs-graphics-libnsgif-LICENSE.libnsgif,type2-runtime-copyright.txt}; do
    [[ -s $file ]] || { echo "Missing distribution input: $file" >&2; exit 1; }
done
awk '/^Ubuntu binary,/{packages=1; next} /^$/{packages=0} packages {print $3}' "$inventory" |
while read -r source; do
    compgen -G "$prefix/ubuntu/$source/*.dsc" >/dev/null || exit 1
done
awk '/^Packaged ELF files/{files=1; next} /^$/{files=0} files {print $1 "  " $2}' "$inventory" |
    (cd squashfs-root && sha256sum --check --strict --quiet)
echo "Distribution archive and embedded inventory verified."
