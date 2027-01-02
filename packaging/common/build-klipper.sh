#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
source "$(dirname "$0")/dependencies.sh"

# Explicit cache entries prevent CMake from selecting a host OBS installation.
for file in include/obs/obs.h lib/libobs.so bin/obs-ffmpeg-mux bin/obs-nvenc-test; do
    if [[ ! -f $prefix/$file ]]; then
        echo "Missing private $file. Run build-obs.sh first." >&2
        exit 1
    fi
done
cmake -S "$repo" -B "$work/klipper-build" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DKLIPPER_PORTABLE=ON -DBUILD_TESTING=OFF \
    -DOBS_INCLUDE_DIR="$prefix/include" -DOBS_LIB="$prefix/lib/libobs.so" \
    -DOBS_FFMPEG_MUX_EXECUTABLE="$prefix/bin/obs-ffmpeg-mux" \
    -DOBS_NVENC_TEST="$prefix/bin/obs-nvenc-test" \
    -DKLIPPER_REQUIRE_GIT_METADATA="${KLIPPER_REQUIRE_GIT_METADATA:-OFF}" \
    -DKLIPPER_BUILD_NUMBER="${KLIPPER_BUILD_NUMBER:-local}"
cmake --build "$work/klipper-build" --parallel "$jobs"
