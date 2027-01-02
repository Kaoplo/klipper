#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail

# Keep the final link independent of Alpine's CRT, libc and library search paths.
prefix=/opt/static
lib=$prefix/lib
inc=$prefix/include
(
    cd runtime/src/runtime
    gcc -std=gnu99 -Os -D_FILE_OFFSET_BITS=64 -DGIT_COMMIT='"Klipper-20251108"' \
        -fPIE -ffunction-sections -fdata-sections -I"$inc" -I"$inc/squashfuse" -I"$inc/fuse3" \
        -c runtime.c -o runtime.o
    gcc -nostdlib -static-pie -Wl,--gc-sections,-Map=/out/link.map -T data_sections.ld \
        "$lib/rcrt1.o" "$lib/crti.o" runtime.o -Wl,--start-group \
        "$lib"/lib{squashfuse,squashfuse_ll,zstd,z,fuse3,mimalloc,c}.a \
        -Wl,--end-group "$lib/crtn.o" -o /out/runtime-x86_64
)
for library in squashfuse squashfuse_ll zstd z fuse3 mimalloc c; do
    grep -Fq "$lib/lib$library.a(" /out/link.map
done
strip --strip-unneeded /out/runtime-x86_64
printf 'AI\002' | dd of=/out/runtime-x86_64 bs=1 seek=8 conv=notrunc
readelf -l -d /out/runtime-x86_64 > /tmp/elf
if grep -Eq 'INTERP|NEEDED' /tmp/elf; then
    echo "Expected a static runtime" >&2
    exit 1
fi
/out/runtime-x86_64 --appimage-version 2>&1 | grep -Fx 'AppImage runtime version: Klipper-20251108'
apk info -v --no-network | sort >/out/alpine-packages.txt
sha256sum Dockerfile runtime.tsv libraries.sh build.sh >/out/recipe.sha256
(cd /out && sha256sum runtime-x86_64 link.map alpine-packages.txt recipe.sha256 >SHA256SUMS)
