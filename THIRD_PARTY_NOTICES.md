# Third-party notices

Klipper is licensed under [GPL-3.0-or-later](LICENSE). The following projects retain their own copyrights and licenses. These notices cover Klipper's Linux recording engine, the two OBS helpers shipped with the native build and the principal libraries it uses.

## OBS Studio

Klipper uses **libobs**, the recording engine developed by the [OBS Project](https://obsproject.com/) and its contributors. We thank the OBS developers for the screen capture, audio, encoding, recording and replay technology that powers Klipper. Klipper is an independent project with no affiliation with or endorsement by the OBS Project.

[OBS Studio](https://github.com/obsproject/obs-studio) is distributed under the [GNU GPL version 2](LICENSES/GPL-2.0-or-later.txt) or any later version (`GPL-2.0-or-later`), with separate notices for individual files. See the [upstream license declaration](https://github.com/obsproject/obs-studio/blob/33.0.3/README.rst) and [libobs header](https://github.com/obsproject/obs-studio/blob/33.0.3/libobs/obs.h). Copyright © 2023 Lain Bailey and other OBS contributors, as credited in the respective source files.

### Helpers included in the Linux build

The native build copies these executables from the build system's OBS installation. The experimental portable build compiles both from the pinned OBS sources.

| Executable | Purpose | Upstream source |
| --- | --- | --- |
| `obs-ffmpeg-mux` | Combines encoded streams into recording and replay files. | [FFmpeg mux helper](https://github.com/obsproject/obs-studio/tree/33.0.3/plugins/obs-ffmpeg/ffmpeg-mux) |
| `obs-nvenc-test` | Detects NVIDIA hardware encoding capabilities. | [NVENC test helper](https://github.com/obsproject/obs-studio/tree/33.0.3/plugins/obs-nvenc/obs-nvenc-test) |

The native archive uses the host's `libobs`, `libobs-opengl`, OBS data and modules. Klipper loads `linux-pipewire`, `linux-capture`, `linux-pulseaudio`, `obs-x264`, `obs-ffmpeg` and `obs-nvenc` when available.

### ISC notice for OBS source files

The following notice applies to the [muxer source](https://github.com/obsproject/obs-studio/blob/33.0.3/plugins/obs-ffmpeg/ffmpeg-mux/ffmpeg-mux.c) and OBS utility headers including [platform.h](https://github.com/obsproject/obs-studio/blob/33.0.3/libobs/util/platform.h) and [util_uint64.h](https://github.com/obsproject/obs-studio/blob/33.0.3/libobs/util/util_uint64.h). Each copyright applies to its respective files.

```text
Copyright (c) 2023 Lain Bailey <lain@obsproject.com>
Copyright (c) 2020 Hans Petter Selasky <hps@selasky.org>

Permission to use, copy, modify, and distribute this software for any
purpose with or without fee is hereby granted, provided that the above
copyright notice and this permission notice appear in all copies.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
```

## Other system dependencies

The native Linux archive relies on the following separately installed components. Their versions and enabled features depend on the distribution.

| Component | Use in Klipper | Copyright and licensing |
| --- | --- | --- |
| [Qt 6](https://github.com/qt/qtbase) | Core, GUI, Widgets and D-Bus. Qt Test is used in the test suite. | The Qt Company Ltd. and contributors. The open-source modules used here offer [LGPLv3](LICENSES/LGPL-3.0-only.txt) and [GPLv3](LICENSE) options. See [Qt licensing](https://doc.qt.io/qt-6/licensing.html) for module-specific terms. |
| [GLib](https://gitlab.gnome.org/GNOME/glib) | Main loop, file operations and launching FFmpeg. | Copyright © 1995–1997 Peter Mattis, Spencer Kimball and Josh MacDonald, with contributions from the GLib team and others. [LGPL-2.1-or-later](LICENSES/LGPL-2.1-or-later.txt). |
| [FFmpeg](https://github.com/FFmpeg/FFmpeg) | OBS uses FFmpeg libraries for encoding and file output. Klipper also invokes the separate `ffmpeg` command for video-only files. | FFmpeg developers. Primarily [LGPL-2.1-or-later](LICENSES/LGPL-2.1-or-later.txt). Enabling GPL components or version 3 changes the applicable terms. See [FFmpeg licensing](https://ffmpeg.org/doxygen/trunk/md_LICENSE.html) and run `ffmpeg -L` for the installed command's license. |
| [x264](https://www.videolan.org/developers/x264.html) | Software H.264 encoding through `obs-x264`. | x264 project and contributors. The [open-source headers](https://github.com/mirror/x264/blob/master/x264.h) specify [GPL-2.0-or-later](LICENSES/GPL-2.0-or-later.txt). |

Klipper also uses desktop services provided by [PipeWire](https://pipewire.org/), [PulseAudio](https://www.freedesktop.org/wiki/Software/PulseAudio/) or a compatible server, and [XDG Desktop Portal](https://flatpak.github.io/xdg-desktop-portal/docs/). These services and GPU drivers are supplied by the host.

## Header notices

[SIMDe](https://github.com/simd-everywhere/simde) provides portable SIMD headers used by libobs. The [NVENC helper](https://github.com/obsproject/obs-studio/blob/33.0.3/plugins/obs-nvenc/obs-nvenc-test/obs-nvenc-test.cpp) uses FFmpeg's [nv-codec-headers](https://github.com/FFmpeg/nv-codec-headers/tree/n13.1.15.0/include/ffnvcodec). The NVIDIA header notices apply to the headers only.

The MIT permission and warranty terms below apply to the respective MIT-licensed files of both projects. Some SIMDe support headers carry a separate [CC0-1.0 dedication](https://creativecommons.org/publicdomain/zero/1.0/).

```text
SIMDe project
Copyright (c) 2017 Evan Nemerson <evan@nemerson.com>

SIMDe headers
Copyright (c) 2017-2020 Evan Nemerson <evan@nemerson.com>
Copyright (c) 2021 Evan Nemerson <evan@nemerson.com>
Copyright (c) 2015-2017 John W. Ratcliff <jratcliffscarab@gmail.com>
Copyright (c) 2015 Brandon Rowlett <browlett@nvidia.com>
Copyright (c) 2015 Ken Fast <kfast@gdeb.com>
Copyright (c) 2017 Hasindu Gamaarachchi <hasindu@unsw.edu.au>
Copyright (c) 2018 Jeff Daily <jeff.daily@amd.com>
2023 Yi-Yen Chung <eric681@andestech.com> (Copyright owned by Andes Technology)
2023 Ju-Hung Li <jhlee@pllab.cs.nthu.edu.tw> (Copyright owned by NTHU pllab)

nv-codec-headers (nvEncodeAPI.h, dynlink_nvcuvid.h, dynlink_cuviddec.h)
Copyright (c) 2010-2026 NVIDIA Corporation

nv-codec-headers (dynlink_loader.h, dynlink_cuda.h)
Copyright (c) 2016

MIT License
Permission is hereby granted, free of charge, to any person obtaining
a copy of this software and associated documentation files (the
"Software"), to deal in the Software without restriction, including
without limitation the rights to use, copy, modify, merge, publish,
distribute, sublicense, and/or sell copies of the Software, and to
permit persons to whom the Software is furnished to do so, subject to
the following conditions:

The above copyright notice and this permission notice shall be
included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE
LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
```

## Private recording dependencies

The [portable build](docs/appimage-plan.md#milestone-3--private-dependencies) uses [x264](https://github.com/mirror/x264/blob/c24e06c2e184345ceb33eb20a15d1024d9fd3497/x264.h) from the x264 project and contributors, under GPL-2.0-or-later. Its FFmpeg build enables GPL components including x264. See the [FFmpeg license overview](https://ffmpeg.org/legal.html) and the license files in the exact source archives.

The build also uses NVIDIA's [NVENC headers](https://github.com/FFmpeg/nv-codec-headers/blob/n13.0.19.0/include/ffnvcodec/nvEncodeAPI.h) and Troy D. Hanson's [uthash](https://github.com/troydhanson/uthash/blob/v2.3.0/src/uthash.h). The respective headers contain their copyright and permission notices.

The AppImage includes Qt plugins and shared libraries collected by [linuxdeploy](https://github.com/linuxdeploy/linuxdeploy) and the [Type 2 runtime](https://github.com/AppImage/type2-runtime). Distribution builds include package copyrights, component licenses and a dependency inventory under `usr/share/licenses/klipper`. Open **About → Third-party notices** to read them offline. See the [redistribution guide](docs/redistribution.md) for the matching source archive and runtime provenance limitations.

## Build versions and sources

The repository contains the application source. Build instructions are in the [Linux guide](docs/linux-guide.md). **About** identifies the Klipper revision. Each GitHub Actions archive includes `build-packages.txt`, which records the Arch Linux package versions used for that build. The OBS links above refer to the reviewed 33.0.3 source tree. The rolling CI environment may use a different release.

For the helpers, look up the recorded `obs-studio` package version in the [Arch packaging history](https://gitlab.archlinux.org/archlinux/packaging/packages/obs-studio/-/commits/main). The corresponding package recipe identifies upstream inputs, build options and distribution patches. These references identify upstream projects and build inputs. The inventory alone does not provide the complete corresponding source for a binary distribution.
