# AppImage implementation plan

> **Archived.** This document records earlier research and design decisions. Use the [current guides](../README.md) for commands, support status and release checks.

**Goal** — Ship one Linux x86-64 executable that can record and save replays without a separate installation of OBS Studio, Qt or FFmpeg. Preserve the native Arch development build. See the [runtime inventory and layout](linux-packaging.md#shared-runtime) and [packaging roadmap](../../ROADMAP.md#packaging).

The first deliverable is a GitHub Actions artifact. Public release publication, signing, automatic updates, ARM64, Windows, Flatpak and new gaming features are separate work.

## Milestones

Milestones 1–7 and the documentation for milestone 8 are implemented. The [manual compatibility matrix](linux-packaging.md#release-checks) remains open. The local checks cover CachyOS x86-64 and the Docker build. Confirm hosted workflow runs and downloaded artifacts before using them for a release.

| Step | Deliverable | Acceptance check |
| --- | --- | --- |
| 1 | Relocatable OBS runtime discovery | Native layouts still work. Moving a portable tree changes the resolved library, module, data and executable paths together. Missing bundle files produce diagnostics. |
| 2 | Desktop integration | Embed the icon fallback. Install a launcher targeting the persistent AppImage path. Test shortcuts after restarting, moving or replacing the image and preserve user-created launchers. |
| 3 | Private dependencies | Build compatible, pinned x264, FFmpeg and OBS sources. Confirm features, licenses and module outputs. |
| 4 | Standalone AppDir | Stage the private runtime, Klipper, Qt, launcher and desktop assets. Test it outside the build tree on a desktop without OBS. |
| 5 | AppImage | Produce a Type 2 image. Test normal mounting and extraction, paths containing spaces and arbitrary working directories. |
| 6 | Redistribution | Include license texts and notices. Generate an inventory and matching source archive, including build scripts, flags, submodules and patches. |
| 7 | GitHub Actions | Build, test and upload versioned artifacts automatically. Keep the existing Arch checks. |
| 8 | Distribution documentation | Document local builds, installation, host requirements, troubleshooting and tested environments. Update the roadmap with verified results. |

## Milestone 1 — Runtime discovery

[RuntimePaths](../../src/recording_engine/core/runtime_paths.cpp) separates installation details from recording settings. The GUI selects the mode at build time so an incomplete portable installation cannot silently switch to the native search policy.

- **Native** is the default. Under `/usr`, prefer `lib/obs-modules/core` when it contains `obs-ffmpeg.so`, otherwise use `lib/obs-plugins`. Match the data directory under `share/obs`. Resolve FFmpeg from the user's search path once and use that executable for both recording and replay finalization.
- **Portable** uses `-DKLIPPER_PORTABLE=ON`. The real executable must live in `<prefix>/bin`. The installed GUI searches `$ORIGIN/../lib`. Startup checks the OBS libraries, two core effects, all six module binaries and their English locales, both helpers and FFmpeg. Internal library symlinks are supported. A link escaping the prefix fails validation. Klipper checks the loaded libobs and the two effect paths returned by libobs before starting capture.
- **Graphics** uses a separate Wayland connection for each OBS session when Qt runs on Wayland and both libobs and the build support wayland-client. Sharing Qt's connection can dispatch stale OBS keyboard callbacks after saving settings. Other builds retain the OBS platform default. Verify a real Wayland session with XWayland disabled before advertising that configuration.

Run from the repository root with the usual [native build prerequisites](../development.md#development-environment).

```bash
cmake -S . -B build/portable -G Ninja -DKLIPPER_PORTABLE=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/portable --parallel
ctest --test-dir build/portable --output-on-failure
cmake --install build/portable --prefix "$PWD/build/Klipper.AppDir/usr"
```

This switch changes discovery and startup checks only. At this milestone the install step supplies the GUI, helpers and desktop assets. Running the build-tree executable directly or launching the incomplete installation will report a runtime error. Milestones 3–5 supply the remaining dependencies and package the image. Use a separate default build directory for everyday development.

The [runtime tests](../../tests/runtime_paths.cpp) use temporary directories and a stand-in FFmpeg executable. They exercise path selection and process launching independently of a graphical session. A complete package still needs checks for every shared library, shader, plugin dependency and real encoder.

## Milestone 2 — Desktop integration

1. Embed the fallback icon alongside the desktop entry. Keep the application ID `hu.pawz.klipper` consistent across Qt, the launcher and portal registration.
2. Keep installation opt-in under **Settings → Shortcuts**. Use the persistent AppImage filename for the launcher and store the menu icon outside the temporary mount. Preserve native development launchers.
3. After moving the image, start it once from its new location and offer to update an unchanged Klipper-generated entry. Preserve manually created or edited entries. Replacing an image at the same path should require no repair.
4. Test with an isolated applications directory and a simulated shortcuts portal. Cover spaces and special characters, restart, move, replacement and user edits. Repeat on a real mounted image during milestone 5.

The [launcher implementation](../../src/frontend/shortcuts/desktop_launcher.cpp) uses `APPIMAGE` in portable builds. It writes `applications/hu.pawz.klipper.desktop` and installs the icon under `icons/hicolor/512x512/apps/` in the user's XDG data directory (normally `~/.local/share`). The **Update Desktop Entry** button appears only when the generated entry differs from the desired one and its stored checksum still matches. Klipper checks again when clicked. The [shortcut tests](../../tests/shortcuts.cpp) use temporary executable files and a private D-Bus service.

## Milestone 3 — Private dependencies

Run the [private build](../../packaging/common/build-private.sh) from the repository root on Linux x86-64. It writes only to the ignored `build/private/` tree and leaves the default developer build alone.

```bash
JOBS=4 packaging/common/build-private.sh
# Repeat the checks without recompiling
packaging/common/verify-private.sh
```

Use a checkout path without spaces for the upstream Make builds. Install a C/C++ toolchain, Bash, Make, CMake 3.28+, extra-cmake-modules, Ninja, NASM, pkg-config, curl, tar, gzip, xz, binutils and the usual GNU utilities. The scripts need development files for Qt 6 Widgets and D-Bus, GLib/GIO, SIMDe, Jansson, zlib, libuuid, X11/XCB (Composite, RandR, SHM, XFixes and Xinerama), Wayland, xkbcommon, OpenGL/EGL, PipeWire, PulseAudio, libdrm, libpci, VA-API and SVT-AV1. The private build supplies OBS, x264 and FFmpeg. Use a fresh build tree after changing source pins or toolchains.

### Inputs and outputs

- [dependencies.sh](../../packaging/common/dependencies.sh) pins x264 at `c24e06c2`, FFmpeg 8.1.4, OBS 33.0.3 at `f2aa9ce6`, nv-codec-headers 13.0.19.0 and uthash 2.3.0. It checks SHA-256 before extraction, including cached downloads. Keep `downloads/` for the eventual source archive.
- [build-ffmpeg.sh](../../packaging/common/build-ffmpeg.sh) builds shared x264 and a recording-focused FFmpeg with GPL support enabled. It includes the FFmpeg command and ffprobe for tests. The selected encoders include libx264, AAC, SVT-AV1 and VA-API H.264, HEVC and AV1. Host libraries still provide VA-API and SVT-AV1.
- [build-obs.sh](../../packaging/common/build-obs.sh) replaces the module list in the extracted OBS source with the [six required modules](linux-packaging.md#files-to-stage). This skips the browser and WebSocket submodule checks. The remaining upstream submodule is Windows-only. Studio, scripting and SRT/RIST output are disabled. The headers, libraries, modules, data and both helpers install under `build/private/prefix/`.
- [build-klipper.sh](../../packaging/common/build-klipper.sh) compiles `build/private/klipper-build/klipper-gui` in portable mode with explicit private OBS paths. Rerun this step alone after editing Klipper. The build directory lacks the final AppDir layout.
- [verify-private.sh](../../packaging/common/verify-private.sh) inspects linkage and symbols with the private library directory first, checks module data, helpers, license inputs and encoder availability, then encodes a synthetic H.264/AAC MP4 and copies its video stream into a second MP4. Inspect `build/private/linkage.txt` and `build/private/build-info.txt` for the resulting library paths and tool versions. These checks do not require recording the desktop or GPU access.

The Ubuntu 24.04 LTS builder compiled the private libraries and packaged Klipper successfully. [OBS 33.0.3 requires FFmpeg 8.0](https://github.com/obsproject/obs-studio/blob/33.0.3/libobs/CMakeLists.txt), while [Ubuntu 24.04 supplies FFmpeg 6.1](https://packages.ubuntu.com/noble/ffmpeg). Check symbol versions and test on a clean Ubuntu desktop before claiming compatibility. Review all transitive libraries and notices during staging and redistribution.

## Milestone 4 — Standalone AppDir

Run the [build script](../../packaging/appimage/build.sh) from the repository root with the milestone 3 prerequisites, qmake6, the Qt Wayland and XCB plugins, and util-linux. The first run downloads a checksum-pinned linuxdeploy release and extracts it without FUSE.

```bash
packaging/appimage/build.sh
build/Klipper.AppDir/AppRun
```

With a verified milestone 3 build, use `packaging/appimage/build.sh --reuse-private` to rebuild Klipper and stage the existing dependencies. Each build replaces the generated `build/Klipper.AppDir` after verification and packages it as an AppImage. Copy the entire directory with symlinks preserved when testing elsewhere.

[Staging](../../packaging/appimage/stage.sh) installs the GUI, helpers, FFmpeg, six OBS modules, shaders, locale data, desktop assets and project notices. It selects Qt client plugins from the qmake6 installation, then runs linuxdeploy on those plugins and the OBS modules. Explicit selection avoids pulling unrelated KDE codecs into the package. [AppRun](../../packaging/appimage/AppRun) resolves binaries, libraries and Qt plugins relative to its own location and forwards arguments. The host supplies glibc, display and graphics libraries, GPU drivers, the PipeWire client and service, audio services and desktop portals.

### Verification

```bash
packaging/appimage/verify.sh
# Run these in a graphical session with the corresponding backend available
QT_QPA_PLATFORM=wayland build/Klipper.AppDir/AppRun --check-obs
QT_QPA_PLATFORM=xcb build/Klipper.AppDir/AppRun --check-obs
```

[Verification](../../packaging/appimage/verify.sh) copies the tree into a path containing spaces, checks symlinks, executable permissions, shared library resolution and symbols, starts Qt offscreen with `--check-runtime`, and exercises H.264/AAC encoding and video-only remuxing. The optional `--check-obs` initializes graphics and checks source, encoder and output registration without creating capture sources.

On CachyOS, the relocated AppDir passed Wayland and XWayland initialization with host OBS, FFmpeg and Qt masked using Bubblewrap. A separate temporary harness linked against Klipper’s recording engine used the staged runtime on an isolated Xvfb desktop. It saved a six-second recording and a 4.04-second replay concurrently with audio capture disabled. Verify live portal selection, audio devices, settings changes, shortcut registration and hardware encoding on clean target desktops before release.

### Ubuntu 24.04 build environment

The [Dockerfile](../../packaging/appimage/Dockerfile) uses Ubuntu’s Qt 6.4.2 packages. Keep container builds in a dedicated output directory to avoid mixing host and Ubuntu libraries.

```bash
docker build -t klipper-builder packaging/appimage
mkdir -p build/ubuntu
docker run --rm --user "$(id -u):$(id -g)" \
  -v "$PWD:/work:ro" -v "$PWD/build/ubuntu:/work/build" klipper-builder
```

Container output appears under `build/ubuntu/appimage/dist/`.

## Milestone 5 — AppImage

Use one of these entry points from the repository root. The [build prerequisites](#milestone-3--private-dependencies) apply to a full local build.

| Command | Starting point |
| --- | --- |
| `packaging/appimage/build.sh --distribution` | Run the [Ubuntu Docker build](../redistribution.md) and verify the AppImage, source archive, inventory and checksums together. |
| `packaging/appimage/build.sh` | Build private dependencies, compile Klipper, stage the AppDir and package it. |
| `packaging/appimage/build.sh --reuse-private` | Reuse the private dependency installation, rebuild Klipper and package it. |
| `packaging/appimage/package.sh` | Package the existing `build/Klipper.AppDir` without rebuilding. |

The [packager](../../packaging/appimage/package.sh) verifies appimagetool 1.9.1 and uses the [source-built Type 2 runtime](../redistribution.md#runtime-provenance). Outside the Ubuntu builder, packaging requires Docker with BuildKit and Python 3 to build and check the same Alpine runtime stage. It reads the compiled version from the staged application, compresses a copy of the AppDir with Zstandard and writes `build/appimage/dist/Klipper-<version>-x86_64.AppImage` and the matching `.sha256` file after verification. Both packaging and automated verification work without FUSE.

Run `packaging/appimage/verify.sh build/appimage/dist/Klipper-0.2.2-x86_64.AppImage` to repeat the checks. The verifier checks the digest, execute permission, architecture and Type 2 signature, runs a renamed image using temporary extraction, then applies the AppDir checks to its extracted contents. See the [Linux guide](../linux-guide.md#testing-a-local-appimage) for normal launch and FUSE troubleshooting.

Both the Ubuntu 24.04 and CachyOS builds passed mounted startup on CachyOS with KDE Wayland and XWayland. The launcher prefers the host’s libva and libva-drm pair for driver compatibility and falls back to the packaged pair. This restored Intel H.264 and HEVC detection for the Ubuntu build. In a separate Xvfb session, the extracted image recorded and saved a replay concurrently using window shortcuts, with system Qt, FFmpeg and OBS hidden and audio inputs disabled. The virtual desktop test also installed and repaired a per-user launcher after moving the image between paths containing spaces. Test desktop-managed global shortcuts and upgrades on each target desktop before distribution.

## Milestone 6 — Redistribution

Use [distribution mode](../redistribution.md) for a candidate release. The [collector](../../packaging/common/redistribution.py) inventories staged binaries and collects license texts, Ubuntu sources, pinned private archives and build metadata. The [verifier](../../packaging/appimage/verify-distribution.sh) checks the source archive and embedded notices against the image. Review runtime provenance and rebuild from the archive before publication.

## Milestone 7 — GitHub Actions

Three independent workflows run on every branch push, pull requests, `v*` tags and manual dispatch. Superseded runs of the same workflow and ref are cancelled. All have read-only repository access. Releases are manual.

- [Build](../../.github/workflows/build.yml) runs two jobs in parallel. The native job retains the Arch Linux build and its separate corresponding-source archive for 14 days. The AppImage job verifies the distribution and uploads separate binary and source artifacts for seven days.
- [Tests](../../.github/workflows/tests.yml) builds and runs the existing CTest suite, including private D-Bus shortcut tests.
- [Lint](../../.github/workflows/lint.yml) checks C++ formatting, runs clang-tidy and checks packaging scripts with ShellCheck.

The AppImage cache key includes runner architecture, Ubuntu package versions and the packaging recipes, options and pins. Only exact hits reuse private libraries, matching sources and configuration. Klipper always recompiles from the checkout with the workflow run number, attempt and Git metadata. The distribution verifier runs on both paths.

## Milestone 8 — Distribution documentation

See [AppImage installation, updates and removal](../linux-guide.md#installing-an-appimage), [local builds](#milestone-5--appimage), [distribution builds](../redistribution.md) and [verification results](linux-packaging.md#release-checks).

See the [license review](../redistribution.md#license-review) for the native helper sources and editable artwork. Real desktop and hardware checks remain on the [roadmap](../../ROADMAP.md#packaging).
