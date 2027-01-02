# AppImage redistribution

Use this mode to prepare a candidate for review. Keep the whole set together for each build, including development downloads. A successful build verifies the collected files. Review licensing compatibility separately before publication.

## Build and verify

Start from a reviewed checkout on Linux x86-64. Use a fresh output directory for releases. The source snapshot includes tracked and non-ignored untracked files in the project source, asset, packaging, test, license and documentation directories. Check `git status --short` before building. Keep credentials outside these directories.

```bash
packaging/appimage/build.sh --distribution
```

Run this single command on the host with Docker and BuildKit available. It builds the Ubuntu image, runs the distribution build inside it and prints the host path to `build/ubuntu/appimage/dist/distribution/Klipper-<version>-corresponding-source.tar.xz`. Inside the project builder the same command runs directly and writes to `/work/build/appimage/dist/distribution/`.

The command already runs `package.sh`. Calling that script separately on your host only repackages the native AppDir into `build/appimage/dist/`. Always pair the source archive with the AppImage in its own distribution directory.

The [build script](../packaging/appimage/build.sh) runs the full private build. The default and `--reuse-private` modes still produce local test images. Distribution mode needs Git, Python 3.11 or newer, network access and Ubuntu 24.04's APT configuration. The [source downloader](../packaging/common/ubuntu-sources.sh) uses private APT lists under the build directory. If an exact installed revision has disappeared from the indexes, refresh the builder and rebuild or restore matching signed indexes. Never substitute a newer source for an older binary.

The output directory contains the versioned AppImage, its individual checksum, the dependency inventory, a corresponding-source tar.xz and SHA256SUMS covering all four files. The [verification script](../packaging/appimage/verify-distribution.sh) runs automatically. Run it only on trusted local builds because it executes the image. An earlier successful set may remain after a failed build. Only publish outputs from a successful job.

## What to inspect

- Open **About → Third-party notices** or extract the image and inspect `usr/share/licenses/klipper`. The [collector](../packaging/common/redistribution.py) compares staged ELF build IDs with private binaries or Ubuntu package files. It records SHA-256 after relocation. The [Ubuntu license table](../packaging/common/licenses/ubuntu.tsv) summarizes primary terms. Check each package copyright for exceptions and additional terms.
- Extract the source archive and follow BUILD.md. It includes Klipper, scripts, private downloads, the modified OBS module list, build options, package versions, license texts, Ubuntu descriptors and source files including distribution patches. Check the internal SHA256SUMS. Compare the rebuilt configuration and module set with the inventory. Build timestamps, commit metadata and repository updates can affect the result.
- Review upstream licenses and rights for artwork, contributors, header-only code and bundled dependencies whenever inputs change. Confirm the matching source remains available alongside each binary. The existing native Arch CI helpers require separate source handling.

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
