# Redistribution and source review

Use the [distribution guide](distribution.md) to pair each application with its sources. This guide covers how to inspect those sources, check the component licenses and rebuild or replace libraries.

## Build and verify

Follow [AppImage packaging](appimage.md#build-a-distribution-bundle) from a reviewed checkout. Use a fresh output directory for releases. Keep the application, source archive, dependency inventory and checksums from the same successful run.

The Ubuntu 24.04 builder provides Git, Python 3.11 or newer and APT. The [source downloader](../packaging/common/ubuntu-sources.sh) uses private APT lists under the build directory. If an exact installed revision has disappeared from the indexes, refresh the builder and rebuild or restore matching signed indexes. Never substitute a newer source for an older binary.

## What to inspect

- Open **About → Third-party notices** or extract the image and inspect `usr/share/licenses/klipper`. The [collector](../packaging/common/redistribution.py) compares staged ELF build IDs with private binaries or Ubuntu package files. It records SHA-256 after relocation. The [Ubuntu license table](../packaging/common/licenses/ubuntu.tsv) summarizes primary terms. Check each package copyright for exceptions and additional terms.
- Extract the source archive and follow BUILD.md. It includes Klipper, scripts, private downloads, the modified OBS module list, build options, package versions, license texts, Ubuntu descriptors and source files including distribution patches. Check the internal SHA256SUMS. Compare the rebuilt configuration and module set with the inventory. Build timestamps, commit metadata and repository updates can affect the result.
- Review upstream licenses and rights for artwork, contributors, header-only code and bundled dependencies whenever inputs change. Confirm the matching source remains available alongside each binary. The [native Arch collector](../packaging/native/collect.py) runs separately.

## Runtime provenance

The [Dockerfile](../packaging/appimage/Dockerfile) builds the x86-64 Type 2 runtime in an Alpine 3.21 stage. The Ubuntu 24.04 stage builds Klipper as before. End users need neither Docker nor Alpine.

The Alpine image digest and direct build tool versions are pinned. The [source list](../packaging/appimage/runtime/runtime.tsv) records URLs, SHA-256 digests and primary licenses for the runtime and six libraries. [Library compilation](../packaging/appimage/runtime/libraries.sh) applies the runtime project's FUSE patch and builds musl, zlib, zstd, mimalloc, FUSE and squashfuse. The [link step](../packaging/appimage/runtime/build.sh) uses explicit startup objects and static archives. Both steps run without network access after tool and source acquisition.

To export only the runtime and its provenance from the repository root, run

```bash
docker build --target runtime --output type=local,dest=build/runtime packaging/appimage
(cd build/runtime && sha256sum --check SHA256SUMS)
```

The distribution archive's `runtime/` directory contains the seven source archives, Alpine package list, recipe hashes, linker map and build checksums. The runtime binary is embedded at the beginning of the AppImage. The [runtime verifier](../packaging/appimage/runtime/verify.py) clears the digest field populated by appimagetool before comparing the embedded bytes with the original SHA-256. See BUILD.md inside the archive for rebuilding and relinking.

Rebuild the Docker builder after changing the Dockerfile, source pins or build scripts. If an Alpine tool version disappears from the repository, restore a matching builder or review and update the pin and repeat the tests. Keep the builder image for long-term rebuilds.

## License review

This review covers the Linux x86-64 build recipes and inspected packages. It is an engineering review of the distribution inputs. A package-level license label alone cannot settle every file-level or legal question.

### Ownership and artwork

On 2027-01-02 Kaoplo confirmed that the two Git author names, Kaoplo and Ivan, belong to the same person, that they have the rights to release the contributed Klipper code under GPL-3.0-or-later and that the [icons](../assets/README.md) were drawn from scratch in Inkscape. The seven PNG sizes entered the repository in commit `c61cd61`. The current C++ sources and tests carry SPDX headers. Recheck authorship and terms for new contributions.

The [Inkscape SVG](../assets/klipper.svg) contains three vector paths with no external image or font dependencies. Both source archives include it alongside the seven PNG exports and [artwork license](../assets/README.md) under `klipper/assets/`.

### AppImage components

The local 0.2.2 and 0.3.0 review builds each identified 118 ELF files and 74 Ubuntu package records from 51 source packages. These counts describe the inspected build only. The 0.3.0 working tree passed archive and embedded notice verification. Recheck the generated inventory for the final tagged build. Use the actual component notices alongside the [Ubuntu summaries](../packaging/common/licenses/ubuntu.tsv), [runtime pins](../packaging/appimage/runtime/runtime.tsv) and [third-party notices](../THIRD_PARTY_NOTICES.md).

| Inputs | Review result and distribution conditions |
| --- | --- |
| Klipper, OBS 33.0.3, x264, FFmpeg 8.1.4 and pciutils | Klipper uses GPL-3.0-or-later. The [OBS declaration](https://github.com/obsproject/obs-studio/blob/33.0.3/README.rst), libobs header and x264 header permit GPLv2 or later. The [FFmpeg recipe](../packaging/common/build-ffmpeg.sh) enables GPL code and x264. Use the GPLv3 option where combining GPL-2.0-or-later code with Klipper. Retain the original notices, OBS plugin-list edit and source inputs. Reject nonfree FFmpeg builds. See [FFmpeg licensing](https://ffmpeg.org/legal.html). |
| Qt 6.4.2 base and Wayland, GLib and other shared LGPL libraries | Use the LGPLv3 option for the Qt client libraries. Preserve applicable LGPL terms, including LGPL-2.1-only where specified. Keep shared libraries replaceable, allow debugging of modifications, provide matching sources and test the extracted application with compatible replacements. See [Qt obligations](https://www.qt.io/development/open-source-lgpl-obligations) and the [rebuild guide](../packaging/common/BUILD.md). |
| D-Bus, Graphite2, libcap and zstd | For the dual-licensed portions select GPL-2.0-or-later for D-Bus, LGPL-2.1-or-later for Graphite2 and BSD-3-Clause for libcap and zstd. Preserve file-specific exceptions. No GPL-2.0-only fallback is needed for those BSD alternatives. |
| GCC runtime, codecs and permissive components | Retain the GCC runtime exception and package copyrights. Preserve MIT, BSD, ISC, IJG, Apache, public-domain and other component notices, including OBS embedded libraries, SIMDe, uthash, NVENC headers and the SVT-AV1 patent terms. Codec patents and third-party driver rights require separate consideration for the intended markets. |
| Type 2 runtime 20251108 | The MIT runtime statically links the FUSE library under LGPL-2.1, with the upstream runtime project's patch. Include the patch, all six library sources, runtime sources and build and relinking instructions. Preserve the ability to replace FUSE and run the result. See [LGPL-2.1 §6](../LICENSES/LGPL-2.1-or-later.txt) and the runtime section above. |

### Native Arch package

The reviewed [Arch 33.1.0-1 recipe](https://gitlab.archlinux.org/archlinux/packaging/packages/obs-studio/-/blob/33.1.0-1/PKGBUILD) declares `GPL-2.0-only` for the whole distro package. [Upstream 33.1.0](https://github.com/obsproject/obs-studio/blob/33.1.0/README.rst) and [libobs](https://github.com/obsproject/obs-studio/blob/33.1.0/libobs/obs.h) expressly permit later versions. The muxer source carries an ISC notice. The NVENC test uses MIT-licensed headers. The two helpers run as separate executables. The native archive does not ship Arch's libobs or the complete OBS plugin set. Preserve both the distro metadata and the upstream grants. Do not assume a GPLv2-only component can be linked into GPLv3 Klipper. Resolve any conflicting terms for the actual linked files before release, particularly when Arch updates OBS.

The [native collector](../packaging/native/collect.py) compares both helpers with the pacman package, verifies the PKGBUILD against OBS.BUILDINFO and the upstream archive against Arch's checksum. It records the full recipe tree, including inline changes and tracked patches, submodules, and matching NVENC, SIMDe and uthash inputs. In 33.1.0-1 the two non-submodule preparation edits affect CEF and the browser plugin. No separate helper patch was listed. Unsupported new source layouts stop the job for review. See [native rebuild instructions](../packaging/native/BUILD.md).

### Publication

Use the [GPLv3 §6(d) download method](https://opensource.org/license/gpl-3-0). Give recipients equivalent access to matching corresponding source alongside each binary at no extra charge. Both build jobs upload source first. Before manually publishing a release, download both pairs, verify versions and checksums, include the required notices and publish the matching sources with the binaries. Preserve the source while the binaries remain available. Temporary CI artifacts are insufficient for permanent release downloads.
