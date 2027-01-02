# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
FROM ubuntu:24.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    build-essential ca-certificates cmake curl extra-cmake-modules file git nasm ninja-build \
    pkg-config util-linux xz-utils qt6-base-dev qt6-qpa-plugins qt6-wayland qmake6 \
    libgl1-mesa-dri libegl-dev libgl-dev libopengl-dev libglib2.0-dev libjansson-dev \
    libdrm-dev libpci-dev libpipewire-0.3-dev libpulse-dev libsimde-dev libsvtav1enc-dev \
    libva-dev libwayland-dev libx11-dev libx11-xcb-dev libxcb-composite0-dev libxcb-randr0-dev \
    libxcb-shm0-dev libxcb-xfixes0-dev libxcb-xinerama0-dev libxcb-xinput-dev libxkbcommon-dev \
    uuid-dev zlib1g-dev && rm -rf /var/lib/apt/lists/*
WORKDIR /work
CMD ["packaging/appimage/build.sh"]
