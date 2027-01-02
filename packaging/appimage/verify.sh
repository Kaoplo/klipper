#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
appdir=$(realpath -e "${1:-$here/../../build/Klipper.AppDir}")
die() { echo "$*" >&2; exit 1; }

while IFS= read -r -d '' link; do
    resolved=$(realpath -e "$link") || die "Broken link: $link"
    [[ $(readlink "$link") != /* && $resolved == "$appdir/"* ]] || die "Nonportable link: $link"
done < <(find "$appdir" -type l -print0)
for program in AppRun usr/bin/{klipper-gui,obs-ffmpeg-mux,obs-nvenc-test,ffmpeg}; do
    [[ -f $appdir/$program && -x $appdir/$program ]] || die "Missing executable: $program"
done
for file in .DirIcon hu.pawz.klipper.{desktop,png} usr/bin/qt.conf \
            usr/plugins/platforms/libq{xcb,offscreen}.so usr/plugins/wayland-shell-integration/libxdg-shell.so \
            usr/share/licenses/klipper/{LICENSE,THIRD_PARTY_NOTICES.md}; do
    [[ -s $appdir/$file ]] || die "Missing resource: $file"
done
compgen -G "$appdir/usr/plugins/platforms/libqwayland*.so" >/dev/null || die "Missing Qt Wayland plugin"

temp=$(mktemp -d)
trap 'rm -rf -- "$temp"' EXIT
root="$temp/Klipper Test.AppDir"
cp -a --reflink=auto "$appdir" "$root"
cd "$temp"
# Run the loader against the relocated tree, including dynamically opened modules.

while IFS= read -r -d '' binary; do
    LD_LIBRARY_PATH="$root/usr/lib" ldd -r "$binary" > "$temp/links" 2>&1 || { cat "$temp/links"; die "Invalid ELF: $binary"; }
    awk -v localdir="$root/usr/lib/" '
        /=> not found|undefined symbol:|version .* not found/ { print; bad=1 }
        $2 == "=>" && index($0, "=> " localdir) == 0 &&
          $1 ~ /^lib(obs|Qt6|avcodec|avdevice|avfilter|avformat|avutil|swresample|swscale|x264|SvtAv1Enc)/ {
            print; bad=1
        }
        END { exit bad }
    ' "$temp/links" || die "Dependency check failed for $binary"
done < <(find "$root/usr" -type f \( -name '*.so*' -o -path "$root/usr/bin/*" ! -name qt.conf \) -print0)

QT_QPA_PLATFORM=offscreen timeout 15 "$root/AppRun" --check-runtime
export LD_LIBRARY_PATH="$root/usr/lib"
ffmpeg="$root/usr/bin/ffmpeg"
"$ffmpeg" -nostdin -loglevel error -f lavfi -i color=size=160x90:rate=10 \
    -f lavfi -i sine=sample_rate=48000 -t 1 -c:v libx264 -c:a aac sample.mp4
"$ffmpeg" -nostdin -loglevel error -i sample.mp4 -map 0:v:0 -c:v copy video.mp4
"$ffmpeg" -nostdin -loglevel error -i video.mp4 -map 0:v:0 -c copy -f null -
echo "AppDir passed relocation, linkage, Qt startup, OBS resources and MP4 checks."
