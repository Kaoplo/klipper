#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
common=$(cd "$(dirname "$0")" && pwd)
"$common/build-ffmpeg.sh"
"$common/build-obs.sh"
"$common/build-klipper.sh"
"$common/verify-private.sh"
