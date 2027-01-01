#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
source "$(dirname "$0")/dependencies.sh"
nasm --version > "$work/nasm-version.txt"
media_sources
mkdir -p "$work/x264-build" "$work/ffmpeg-build"
cd "$work/x264-build"
"$work/src/x264/configure" --prefix="$prefix" --enable-shared --enable-pic --disable-cli --disable-opencl
make -j"$jobs"
make install

cd "$work/ffmpeg-build"
"$work/src/ffmpeg/configure" --prefix="$prefix" --enable-shared --disable-static \
    --disable-debug --disable-doc --disable-ffplay --disable-autodetect --disable-everything \
    --enable-gpl --enable-libx264 --enable-vaapi --enable-libdrm --enable-libsvtav1 \
    --enable-protocol=file,pipe --enable-indev=lavfi --enable-muxer=mp4,mov,matroska,null \
    --enable-demuxer=mov,matroska --enable-parser=h264,hevc,av1,aac,opus \
    --enable-encoder=libx264,aac,libsvtav1,h264_vaapi,hevc_vaapi,av1_vaapi,wrapped_avframe,pcm_s16le \
    --enable-decoder=h264,hevc,av1,aac,rawvideo,wrapped_avframe,pcm_s16le \
    --enable-filter=color,sine,scale,aresample,format,aformat,null,anull
make -j"$jobs"
make install
