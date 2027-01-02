# AppImage scripts

Run `packaging/appimage/build.sh --distribution` from the repository root to create the full bundle. See [build modes and outputs](../../docs/appimage.md) before choosing a faster local build.

- [build.sh](build.sh) coordinates the [builder](Dockerfile), [private dependencies](../common/README.md), staging and verification.
- [stage.sh](stage.sh) assembles the AppDir. [AppRun](AppRun) starts Klipper from that layout.
- [package.sh](package.sh) packs an existing AppDir with the [Type 2 runtime](runtime/README.md).
- [verify.sh](verify.sh) checks the executable. [verify-distribution.sh](verify-distribution.sh) also checks the matching source archive, inventory and hashes.

The verifiers execute packaged code. Use them on trusted builds.
