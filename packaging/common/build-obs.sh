#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
source "$(dirname "$0")/dependencies.sh"
for library in x264 avcodec avdevice avfilter avformat avutil swresample swscale; do
    if [[ ! -f $prefix/lib/lib$library.so ]]; then
        echo "Missing private lib$library. Run build-ffmpeg.sh first." >&2
        exit 1
    fi
done
obs_sources
make -C "$work/src/nv-codec-headers" PREFIX="$prefix" install

# Upstream checks the browser and WebSocket submodules even with the UI off.
# Keep the module setup and replace only the list of enabled plugins.
plugins="$work/src/obs/plugins/CMakeLists.txt"
grep -q '^# Add plugins in alphabetical order' "$plugins"
sed -i '/^# Add plugins in alphabetical order/,$d' "$plugins"
for module in linux-capture linux-pipewire linux-pulseaudio obs-ffmpeg obs-nvenc obs-x264; do
    echo "add_core_module($module)" >> "$plugins"
done
echo 'set_obs_core_modules()' >> "$plugins"

cmake --fresh -S "$work/src/obs" -B "$work/obs-build" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$prefix" -DCMAKE_INSTALL_LIBDIR=lib \
    -DCMAKE_PREFIX_PATH="$prefix" -DUthash_INCLUDE_DIR="$work/src/uthash/src" \
    -DOBS_VERSION_OVERRIDE=33.0.3 -DENABLE_FRONTEND=OFF -DENABLE_SCRIPTING=OFF \
    -DENABLE_CORE_MODULES=ON -DENABLE_RELOCATABLE=ON -DENABLE_WAYLAND=ON \
    -DENABLE_PIPEWIRE=ON -DENABLE_PULSEAUDIO=ON -DENABLE_NVENC=ON \
    -DENABLE_HEVC=ON -DENABLE_NEW_MPEGTS_OUTPUT=OFF
for dep in Libx264 FFmpeg_{avcodec,avdevice,avfilter,avformat,avutil,swresample,swscale}; do
    grep -Fq "${dep}_LIBRARY:FILEPATH=$prefix/lib/" "$work/obs-build/CMakeCache.txt"
    grep -Fxq "${dep}_INCLUDE_DIR:PATH=$prefix/include" "$work/obs-build/CMakeCache.txt"
done
cmake --build "$work/obs-build" --parallel "$jobs"
cmake --install "$work/obs-build" --component Runtime
cmake --install "$work/obs-build" --component Development
