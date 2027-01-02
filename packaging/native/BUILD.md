# Rebuilding the native Arch package

Extract the native source archive and work from its top-level directory. Match the build number and attempt on both downloads. See PROVENANCE.txt for the Klipper revision, helper hashes, Arch recipe commits and upstream revisions. Verify the two helper hashes against the files in the native binary archive.

## OBS helpers

OBS.BUILDINFO records the Arch packager's toolchain and exact dependency versions. OBS.PKGINFO records the binary package metadata. The complete Arch recipe, including local patches and inline preparation commands, is under `arch/obs-studio/`. The `obs-studio/` tree includes the checked-out upstream sources and submodules at the recorded revisions. The NVENC header tree and SIMDe and uthash archives correspond to OBS.BUILDINFO. Their packaging recipes are in `arch/`.

Use a clean x86-64 Arch environment with the dependencies in the OBS PKGBUILD. Match the recorded package versions where possible. Extract the header archives and use the header recipes to install the corresponding versions. Work on a copy of the upstream tree. The submodules have already been populated. Skip Git initialization and fetching, apply the remaining preparation commands in the recipe, then run its CMake configuration from the parent directory of `obs-studio/`. For the reviewed 33.1.0-1 recipe the preparation changes select system CEF and adjust the browser plugin RPATH.

Instead of building all targets, run `cmake --build build --target obs-ffmpeg-mux obs-nvenc-test`. Locate both executables under the build directory. Use matching system libobs and OBS plugins.

## Klipper

Install the native dependencies listed in `klipper/docs/development.md`. The native job's exact package inventory is in build-packages.txt. Supply absolute paths to the rebuilt helpers.

```bash
cmake -S klipper -B klipper-build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=OFF -DCMAKE_INSTALL_BINDIR=bin \
  -DOBS_FFMPEG_MUX_EXECUTABLE=/path/to/obs-ffmpeg-mux \
  -DOBS_NVENC_TEST=/path/to/obs-nvenc-test
cmake --build klipper-build
cmake --install klipper-build --prefix "$PWD/installed"
```

The extracted checkout lacks Git metadata. Build IDs and timestamps may differ. The native application still uses system libraries, modules and services.
