# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
FROM alpine:3.21@sha256:bc21487101ae47172509130ee1092cc273a831968d64b617776d1f69c81e42ab AS runtime-tools
RUN apk add --no-cache \
    gcc=14.2.0-r4 binutils=2.43.1-r3 musl-dev=1.2.5-r12 linux-headers=6.6-r1 \
    make=4.4.1-r2 autoconf=2.72-r0 automake=1.17-r0 libtool=2.4.7-r3 \
    meson=1.6.1-r0 pkgconf=2.3.0-r0 patch=2.7.6-r10 bash=5.2.37-r0 \
    xz=5.8.5-r0 curl=8.14.1-r3
WORKDIR /runtime
COPY runtime/runtime.tsv ./
COPY runtime/sources/ /out/sources/
RUN while read -r name url sha license; do \
        test -f "/out/sources/$name" || curl -fsSL --retry 3 --proto '=https' "$url" -o "/out/sources/$name" || exit 1; \
        echo "$sha  /out/sources/$name" | sha256sum -c - || exit 1; \
    done < runtime.tsv

FROM runtime-tools AS runtime-build
COPY runtime/libraries.sh ./
RUN --network=none bash libraries.sh
COPY runtime/build.sh Dockerfile ./
RUN --network=none bash build.sh

FROM scratch AS runtime
COPY --from=runtime-build /out/ /

FROM ubuntu:24.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    build-essential ca-certificates cmake curl extra-cmake-modules file git nasm ninja-build \
    pkg-config util-linux xz-utils qt6-base-dev qt6-qpa-plugins qt6-wayland qmake6 \
    libgl1-mesa-dri libegl-dev libgl-dev libopengl-dev libglib2.0-dev libjansson-dev \
    libdrm-dev libpci-dev libpipewire-0.3-dev libpulse-dev libsimde-dev libsvtav1enc-dev \
    libva-dev libwayland-dev libx11-dev libx11-xcb-dev libxcb-composite0-dev libxcb-randr0-dev \
    libxcb-shm0-dev libxcb-xfixes0-dev libxcb-xinerama0-dev libxcb-xinput-dev libxkbcommon-dev \
    uuid-dev zlib1g-dev && rm -rf /var/lib/apt/lists/*
RUN python3 --version
WORKDIR /work
CMD ["packaging/appimage/build.sh"]
COPY --from=runtime-build /out/ /opt/klipper-runtime/
