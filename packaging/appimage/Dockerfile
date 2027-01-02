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
RUN <<'EOF'
set -eu
verify() {
    echo "$sha  $1" | sha256sum -c - || {
        echo "Expected SHA-256 $sha for $name, got:" >&2
        sha256sum "$1" >&2
        return 1
    }
}

fetch() {
    echo "Downloading $name from $1"
    curl -fsSL --proto '=https' --connect-timeout 15 --max-time 90 \
        --retry 3 --retry-all-errors --retry-max-time 120 "$1" -o "$archive.part" || return 1
    verify "$archive.part"
}

while read -r name url sha _; do
    archive="/out/sources/$name"
    if [ -f "$archive" ]; then
        echo "Using local $name"
        verify "$archive"
        continue
    fi

    if ! fetch "$url"; then
        case "$name" in
            musl-1.2.5.tar.gz) mirror="https://sources.buildroot.net/musl/$name" ;;
            zlib-1.3.1.tar.gz) mirror="https://distfiles.alpinelinux.org/distfiles/v3.21/$name" ;;
            *) echo "No verified download for $name" >&2; exit 1 ;;
        esac
        echo "Primary download failed verification or transfer. Trying mirror for $name." >&2
        fetch "$mirror" || exit 1
    fi
    mv "$archive.part" "$archive"
done < runtime.tsv
EOF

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
