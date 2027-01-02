#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cache=$1
shift
mkdir -p "$cache/apt/lists/partial" "$cache/ubuntu"
cd "$cache/apt"
sed -e 's/^Types: deb$/Types: deb-src/' -e 's/^Components:.*/Components: main universe/' \
    -e 's/ noble-backports//' /etc/apt/sources.list.d/ubuntu.sources > ubuntu.sources
opts=(-o Dir::Etc::sourcelist="$PWD/ubuntu.sources" -o Dir::Etc::sourceparts=- \
      -o Dir::State::lists="$PWD/lists" -o Dir::Cache="$PWD")
apt-get "${opts[@]}" update --error-on=any
cd ../ubuntu
apt-get "${opts[@]}" source --download-only --only-source "$@"
