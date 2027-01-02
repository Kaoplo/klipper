#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail

common=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
repo=$(cd "$common/../.." && pwd)
work="$repo/build/private"
prefix="$work/prefix"
# Used by the build scripts sourcing this file.
# shellcheck disable=SC2034
jobs=${JOBS:-4}
mkdir -p "$work/downloads" "$prefix"
export PKG_CONFIG_PATH="$prefix/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
export LD_LIBRARY_PATH="$prefix/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

unpack() {
    local name=$1 archive="$work/downloads/$2" sha=$3 url=$4
    if [[ ! -f $archive ]]; then
        curl --fail --location --retry 3 --proto '=https' "$url" -o "$archive.part" || exit 1
        echo "$sha  $archive.part" | sha256sum --check || exit 1
        mv "$archive.part" "$archive"
    fi
    echo "$sha  $archive" | sha256sum --check || exit 1
    mkdir -p "$work/src/$name"
    tar -xf "$archive" --strip-components=1 -C "$work/src/$name"
}

media_sources() {
    unpack x264 x264.tar.gz 090d730e867fc63631782a1287974635d1237d0fa7c6fd1d09fd543620a56689 \
        https://codeload.github.com/mirror/x264/tar.gz/c24e06c2e184345ceb33eb20a15d1024d9fd3497
    unpack ffmpeg ffmpeg-8.1.4.tar.xz 8155bdaf6640bfcec206d543a152832d1737a225eb64edf7d9e4f912f0f04bac \
        https://ffmpeg.org/releases/ffmpeg-8.1.4.tar.xz
}

obs_sources() {
    unpack obs obs.tar.gz 5fb88750fd5c15f68a41eea562ff3f6dc2bf9d07e4d30c7a37897a78c48dd91d \
        https://codeload.github.com/obsproject/obs-studio/tar.gz/f2aa9ce69caa7239ef26660b5889de4f53d9880e
    unpack nv-codec-headers nv-codec-headers.tar.gz 86d15d1a7c0ac73a0eafdfc57bebfeba7da8264595bf531cf4d8db1c22940116 \
        https://codeload.github.com/FFmpeg/nv-codec-headers/tar.gz/refs/tags/n13.0.19.0
    unpack uthash uthash.tar.gz e10382ab75518bad8319eb922ad04f907cb20cccb451a3aa980c9d005e661acc \
        https://codeload.github.com/troydhanson/uthash/tar.gz/refs/tags/v2.3.0
}
