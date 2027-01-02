#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail

while read -r name url sha license; do
    echo "$sha  /out/sources/$name" | sha256sum -c -
    dir=${name%%[-.]*}
    mkdir "$dir"
    tar -xf "/out/sources/$name" -C "$dir" --strip-components=1
done <runtime.tsv

export MAKEFLAGS=-j5
prefix=/opt/static
(cd musl && ./configure --prefix="$prefix" --disable-shared && make && make install)
export CFLAGS="-Os -fPIC -ffunction-sections -fdata-sections -I$prefix/include"
export LDFLAGS="-L$prefix/lib"
export PKG_CONFIG_PATH="$prefix/lib/pkgconfig"
(cd zlib && ./configure --static --prefix="$prefix" && make && make install)
make -C zstd/lib libzstd.a
cp zstd/lib/libzstd.a "$prefix/lib/"
cp zstd/lib/zstd*.h "$prefix/include/"
gcc $CFLAGS -DNDEBUG -DMI_MALLOC_OVERRIDE -Imimalloc/include -c mimalloc/src/static.c -o mimalloc.o
ar rcs "$prefix/lib/libmimalloc.a" mimalloc.o

patch -d fuse -p1 <runtime/patches/libfuse/mount.c.diff
meson setup fuse-build fuse --prefix="$prefix" --libdir=lib --default-library=static \
    -Dutils=false -Dtests=false -Dexamples=false -Ddisable-libc-symbol-version=true
meson compile -C fuse-build -j5
meson install -C fuse-build
(cd squashfuse && ./autogen.sh && ./configure --prefix="$prefix" --disable-shared \
    CPPFLAGS="-I$prefix/include" && make && make install)
cp squashfuse/*.h "$prefix/include/squashfuse/"
