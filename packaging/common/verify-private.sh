#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
source "$(dirname "$0")/dependencies.sh"
export LC_ALL=C
die() { echo "$*" >&2; exit 1; }

# Keep the upstream license inputs available for the source archive.
for notice in obs/COPYING obs/libobs/obs.h x264/COPYING x264/x264.h ffmpeg/LICENSE.md \
              ffmpeg/COPYING.GPLv2 nv-codec-headers/include/ffnvcodec/nvEncodeAPI.h uthash/src/uthash.h; do
    [[ -s $work/src/$notice ]] || die "Missing upstream notice: $notice"
done
modules=(linux-capture linux-pipewire linux-pulseaudio obs-ffmpeg obs-nvenc obs-x264)
plugins="$prefix/lib/obs-modules/core"
installed=("$plugins"/*.so)
[[ ${#installed[@]} == ${#modules[@]} ]] || die "Unexpected module count in $plugins"
binaries=("$work/klipper-build/klipper-gui" "$prefix"/bin/{ffmpeg,ffprobe,obs-ffmpeg-mux,obs-nvenc-test})
for binary in "${binaries[@]}"; do
    [[ -x $binary ]] || die "Missing program: $binary"
done
for module in "${modules[@]}"; do
    binaries+=("$plugins/$module.so")
    locale="$prefix/share/obs/obs-modules/core/$module/locale/en-US.ini"
    [[ -s $locale ]] || die "Missing locale: $locale"
done
for effect in default format_conversion; do
    [[ -s $prefix/share/obs/libobs/$effect.effect ]] || die "Missing effect: $effect"
done
[[ ! -e $prefix/bin/obs ]] || die "Unexpected OBS frontend"
binaries+=("$prefix"/lib/{libobs,libobs-opengl,libavcodec,libavformat,libavdevice,libavfilter,libavutil,libswresample,libswscale,libx264}.so)
report="$work/linkage.txt"
: > "$report"
for binary in "${binaries[@]}"; do
    [[ -s $binary ]] || die "Missing binary: $binary"
    echo "$binary" >> "$report"
    ldd -r "$binary" >> "$report"
done
awk -v prefix="$prefix/lib/" '
    /=> not found|undefined symbol:/ { print; bad=1 }
    $1 ~ /^lib(obs(-opengl)?|av(codec|device|filter|format|util)|sw(resample|scale)|x264)\.so/ &&
        $2 == "=>" && index($3, prefix) != 1 { print; bad=1 }
    END { exit bad }
' "$report" || die "Missing libraries or unexpected host dependencies in $report"
grep -Fq "=> $prefix/lib/libobs.so" "$report" || die "Private libobs not linked"
grep -Fq "=> $prefix/lib/libx264.so" "$report" || die "Private x264 not linked"

ffmpeg="$prefix/bin/ffmpeg"
ffprobe="$prefix/bin/ffprobe"
encoders=$("$ffmpeg" -hide_banner -encoders)
for codec in libx264 aac libsvtav1 h264_vaapi hevc_vaapi av1_vaapi; do
    grep -qw "$codec" <<<"$encoders" || die "Missing encoder: $codec"
done
config=$("$ffmpeg" -hide_banner -buildconf)
[[ $config == *--enable-gpl* && $config != *--enable-nonfree* ]] || die "Unexpected FFmpeg license options"
# Exercise the same video-only remux as Klipper without opening capture devices.
sample="$work/test clip.mp4"
video="$work/video only.mp4"
"$ffmpeg" -nostdin -loglevel error -y -f lavfi -i color=size=160x90:rate=10 \
    -f lavfi -i sine=sample_rate=48000 -t 1 -c:v libx264 -c:a aac "$sample"
"$ffmpeg" -nostdin -loglevel error -y -i "$sample" -map 0:v:0 -c:v copy "$video"
streams() {
    "$ffprobe" -v error -show_entries stream=codec_name -of csv=p=0 "$1"
}
[[ $(streams "$sample") == $'h264\naac' && $(streams "$video") == h264 ]] || die "Remux verification failed"
{
    for tool in cmake ninja cc c++ pkg-config; do
        printf '%s ' "$tool"
        "$tool" --version | sed -n 1p
    done
    cat "$work/nasm-version.txt"
    for pkg in Qt6Core SvtAv1Enc libva libdrm libpulse libpipewire-0.3 wayland-client; do
        version=$(pkg-config --modversion "$pkg")
        echo "$pkg $version"
    done
    grep '^#define LIBOBS_API_.*_VER ' "$prefix/include/obs/obs-config.h"
    grep '^#define X264_POINTVER' "$prefix/include/x264_config.h"
    "$ffmpeg" -version
    sha256sum "$common"/*.sh
} > "$work/build-info.txt"
echo "Verified private runtime, H.264/AAC recording and video-only remux."
