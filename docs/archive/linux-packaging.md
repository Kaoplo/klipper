# Packaging Klipper for Linux

> **Archived.** This document records earlier research and design decisions. Use the [current guides](../README.md) for commands, support status and release checks.

For AppImage release candidates, follow the [redistribution and verification guide](../redistribution.md).

**Linux x86-64** · The [AppImage](appimage-plan.md#milestone-5--appimage) has been tested on CachyOS. Flatpak packaging is planned.

The goal is to let someone download Klipper, record a screen and save a replay **without installing OBS Studio**. Start with an AppImage while the game and VR integrations are being designed. Use the same dependency versions and installation layout for a later Flatpak.

The [AppImage plan](appimage-plan.md) tracks the eight implementation milestones. See the [packaging roadmap](../../ROADMAP.md#packaging) for overall progress. See [Flatpak and planned features](flatpak-compatibility.md) for the risks behind this recommendation.

## Choosing the first format

| Question | AppImage | Flatpak |
| --- | --- | --- |
| What does the user install? | One executable. Normal mounting requires [FUSE](https://docs.appimage.org/user-guide/troubleshooting/fuse.html). | Flatpak, the app and its shared runtime. A downloadable bundle can point to a runtime repository. |
| Who provides Qt and multimedia libraries? | Klipper ships compatible libraries and Qt platform plugins alongside its executable. | The runtime supplies Qt and common libraries. Klipper supplies missing or incompatible components. |
| How do launchers and updates work? | Provide an optional stable launcher. Updates need a separate mechanism or a replacement download. | Desktop integration comes with installation. Repository distribution supports updates. |
| What can Klipper access? | Normal user permissions, subject to desktop and driver policies. | The sandbox exposes selected files, devices and services. Portals handle user grants. |
| Where is the maintenance work? | Compatibility with older distributions, host drivers, Qt plugins and library search paths. | Runtime upgrades, permissions and integration with software outside the sandbox. |
| What matters for games? | Easier to test native helpers and VR runtimes. Sandboxed games still need their own integration. | A game running elsewhere cannot generally load a library private to Klipper's sandbox. |

Flatpak is a good fit for the current recorder, especially for users who prefer software centers and automatic updates. The deciding factor for AppImage first is the planned work on fullscreen games, individual audio streams and VR. If desktop overlays and portal capture cover those needs, the Flatpak can move forward earlier. Building both from the start would expose compatibility issues sooner at the cost of maintaining two build environments.

## What ships today

The native Arch job in the [Build workflow](../../.github/workflows/build.yml) builds against rolling system packages and uploads a development tarball. The [CMake install rules](../../CMakeLists.txt) already put `klipper-gui`, `obs-ffmpeg-mux` and `obs-nvenc-test` together in `bin/` and install a desktop entry and icon. The archive adds artwork, a README and a build package inventory. It still needs compatible host libraries, OBS modules and data.

The parallel AppImage job builds in Docker and uploads the executable and inventory separately from the [source bundle](../redistribution.md). The [Tests workflow](../../.github/workflows/tests.yml) runs the existing regression suite independently of both builds.

## Shared runtime

### Build a matching set of components

The [milestone 3 build](appimage-plan.md#milestone-3--private-dependencies) compiles [OBS 33.0.3](https://github.com/obsproject/obs-studio/tree/33.0.3), x264 and FFmpeg from pinned archives. Run `packaging/common/build-private.sh` to build and check the private installation. The native Arch build continues using system packages.

[build-obs.sh](../../packaging/common/build-obs.sh) disables the Studio frontend and limits the extracted source tree to six core modules before configuring CMake. Preserve this change in the corresponding source archive. Stage only the runtime files below. Exclude the development headers, test utilities and unused frontend API library.

### Files to stage

The [runtime configuration](../../src/recording_engine/core/runtime_paths.cpp) selects six Linux modules. The [module loader](../../src/recording_engine/core/module_loader.cpp) opens each by filename and passes a matching data directory. Scanning the GUI's linked libraries alone will miss them.

| Component | Purpose and verification |
| --- | --- |
| `libobs.so*`, `libobs-opengl.so*` | OBS core and OpenGL rendering. Preserve versioned libraries, required symlinks and the name loaded by the graphics backend. |
| `share/obs/libobs/` | Core effects and shaders used during video initialization. |
| `linux-pipewire.so`, `linux-capture.so` | Portal screen capture and X11 fallback. |
| `linux-pulseaudio.so` | Desktop and microphone sources through PulseAudio or PipeWire's PulseAudio service. |
| `obs-x264.so` | Software H.264 encoder, including on machines without a supported hardware encoder. |
| `obs-ffmpeg.so` | AAC, other available encoders and the [file and replay outputs](https://github.com/obsproject/obs-studio/blob/33.0.3/plugins/obs-ffmpeg/obs-ffmpeg.c). |
| `obs-nvenc.so` | NVIDIA encoding on supported systems. Its presence does not guarantee driver support. |
| `share/obs/obs-modules/core/<module>/` | Matching module data and translations for each selected plugin. |
| `obs-ffmpeg-mux`, `obs-nvenc-test` | Keep both executable beside `klipper-gui`. CMake currently requires both even on non-NVIDIA build hosts. |
| `ffmpeg` | Separate command-line program. [EngineWorker](../../src/frontend/engine_worker.cpp) checks for it and [video-only finalization](../../src/recording_engine/output/video_only.cpp) uses it to remove the silent track. |

Supply Qt 6 Widgets and D-Bus with Wayland and XCB platform support, GLib/GIO, x264, the FFmpeg libraries, PipeWire and PulseAudio clients, and required graphics and display libraries. Inspect the dependencies of **every** helper, module, Qt plugin and library. For example, the reviewed FFmpeg module links to VA-API and PCI libraries in addition to FFmpeg. Resolve the actual dependencies of the chosen build.

The host still supplies the desktop session, working GPU drivers, audio service and suitable portal backends. Wayland screen capture needs PipeWire. Avoid shipping host-specific GPU drivers in the application.

### Use one installation layout

Use the following tree under `Klipper.AppDir/usr` or `/app`. The chosen runtime can supply compatible dependencies such as the FFmpeg command if verified.

```text
bin/
  klipper-gui
  obs-ffmpeg-mux
  obs-nvenc-test
  ffmpeg
lib/
  libobs.so*
  libobs-opengl.so*
  obs-modules/core/          six selected modules
share/
  obs/libobs/
  obs/obs-modules/core/      matching data for each module
  applications/hu.pawz.klipper.desktop
  icons/hicolor/
  metainfo/hu.pawz.klipper.metainfo.xml
  licenses/klipper/
```

1. Resolve the installation prefix from the running executable or explicit package configuration. Use the [portable paths](../../src/recording_engine/core/runtime_paths.cpp) for packaged builds. Keep the system paths for native development. Report missing package files instead of quietly mixing in a host OBS installation.
2. Keep the core effects in the [location libobs searches relative to its executable](https://github.com/obsproject/obs-studio/blob/33.0.3/libobs/obs-nix.c). Verify the graphics module, helper dependencies and FFmpeg command resolve from the intended locations when launched from any directory.
3. Keep `hu.pawz.klipper` consistent across Qt, portal registration, launcher, icons and AppStream metadata. Confirm control of the reverse-DNS domain before publication. [MainWindow](../../src/frontend/main_window.cpp) uses the embedded Qt icon when the theme has no matching icon.
4. Verify native Wayland rendering before limiting X11 access. The reviewed libobs defaults to X11/EGL. Klipper selects Wayland when Qt and OBS expose the required interfaces. Check the [OBS platform and display API](https://github.com/obsproject/obs-studio/blob/33.0.3/libobs/obs-nix-platform.h) against Qt's active display before initializing video. Test with XWayland disabled. A successful PipeWire prompt alone does not establish that rendering works.

## AppImage build

Choose the oldest Linux baseline to support and build Klipper and its bundled libraries against it. A binary built on rolling Arch may require a newer glibc than an older LTS desktop provides. Follow the [AppImage compatibility guidance](https://docs.appimage.org/reference/best-practices.html).

1. Install the shared tree under `Klipper.AppDir/usr`. Put `AppRun`, the desktop file and the matching icon at the AppDir root.
2. Stage the dynamically loaded OBS files explicitly. Select Qt client plugins with [stage.sh](../../packaging/appimage/stage.sh) and collect dependencies with [linuxdeploy](https://docs.appimage.org/packaging-guide/from-source/linuxdeploy-user-guide.html). Check library search paths for the helpers as well as the GUI.
3. Have `AppRun` expose the packaged binaries and plugins to Klipper, including `ffmpeg`. Build the image with [appimagetool](https://github.com/AppImage/appimagetool). Test both the staged tree and the mounted image.
4. The [desktop launcher](../../src/frontend/shortcuts/desktop_launcher.cpp) uses the persistent [`APPIMAGE` path](https://docs.appimage.org/packaging-guide/environment-variables.html). The executable inside `APPDIR` disappears when unmounted. Check shortcuts after a restart and test **Update Desktop Entry** after moving the image.

## Flatpak build

Use a supported Qt 6 branch of [`org.kde.Platform` and `org.kde.Sdk`](https://docs.flatpak.org/en/latest/available-runtimes.html). Build missing dependencies, OBS and Klipper in order under `/app`. Review the [upstream OBS manifest](https://github.com/obsproject/obs-studio/blob/master/build-aux/com.obsproject.Studio.json) for build dependencies. Klipper needs fewer permissions and modules than Studio.

This illustrative manifest fragment assumes working native Wayland rendering. A complete manifest still needs the runtime branch, modules, pinned sources and build options.

```yaml
id: hu.pawz.klipper
runtime: org.kde.Platform
sdk: org.kde.Sdk
command: klipper-gui
finish-args:
  - --socket=wayland
  - --socket=fallback-x11
  - --share=ipc
  - --socket=pulseaudio
  - --device=dri
  - --filesystem=xdg-videos:create
```

Use the ScreenCast portal for the selected PipeWire stream. Test folder grants for additional output locations. Validate NVIDIA and VA-API support on hardware before finalizing [permissions](https://docs.flatpak.org/en/latest/sandbox-permissions.html). Document and justify any extra access required by optional features.

Export the desktop entry, icons and AppStream metadata under the [same application ID](https://docs.flatpak.org/en/latest/conventions.html). Offer a [single-file bundle](https://docs.flatpak.org/en/latest/single-file-bundles.html) for GitHub downloads with a runtime repository configured. Test installation with `flatpak install --user ./Klipper-x86_64.flatpak`. Submit to Flathub for repository updates once the package and feature limitations are documented.

For a future Flatpak workflow, the [Flatpak builder action](https://github.com/flatpak/flatpak-github-actions) can build, test and upload the bundle. This example step assumes a checkout and a runner configured with the matching SDK.

```yaml
- name: Build Klipper Flatpak
  uses: flatpak/flatpak-github-actions/flatpak-builder@v6
  with:
    manifest-path: packaging/flatpak/hu.pawz.klipper.yml
    bundle: Klipper-x86_64.flatpak
    cache: true
    run-tests: true
```

## GitHub Actions and releases

See [workflow triggers and responsibilities](appimage-plan.md#milestone-7--github-actions). The native archive and the AppImage bundle are independent downloads. Use the [distribution recipe](../redistribution.md) for a local rebuild. The AppImage job uploads [two artifacts](../distribution.md#github-actions-builds) from one verified build. Download and retain both before the seven-day expiry if it is a candidate for publication.

GitHub Releases remain manual. Verify the tag, application version and checkout revision, review component licenses and the checks below, and publish the matching image, source archive, inventory and checksums together. Keep the sources available for as long as the downloads are offered. The [native collector](../../packaging/native/collect.py) verifies both helper executables against the pacman package and collects the source trees and packaging changes. Retain the matching native source download if publishing the native build.

### Release checks

**Recorded local results for 0.2.2** — CachyOS x86-64 passed mounted startup and temporary extraction. An isolated Xvfb session exercised simultaneous recording and replay with audio disabled. The Ubuntu 24.04 builder passed relocation, linkage, offscreen Qt startup, H.264/AAC muxing, video-only remuxing and distribution verification. Two Alpine runtime builds produced identical binaries. These results cover a limited set of environments.

**Deferred manual checklist** — Record distribution and version, desktop, session type, GPU and driver, Klipper build information and outcome for each run. Prioritize clean Arch or CachyOS KDE Wayland, Ubuntu 24.04, Fedora GNOME Wayland and KDE X11. Follow with Cinnamon and Hyprland.

| Environment | Acceptance criteria |
| --- | --- |
| Clean CI environment | Inspect all binary dependencies and staged data. Verify executable permissions, Qt platform plugins, packaged FFmpeg and absence of unexpected host OBS paths. |
| Clean desktop without OBS | Launch outside the build directory and from a desktop entry. Verify effects, registered sources, software H.264, AAC, `ffmpeg_muxer` and `replay_buffer`. Record and save a replay simultaneously. Inspect the media and confirm video-only output contains no audio stream. |
| Compatibility desktops | Test the oldest supported distribution and a newer one. Cover KDE and GNOME Wayland, a session without XWayland, X11 fallback, shortcut registration after relaunch, screen denial and restoration, multitrack audio and custom directories. |
| GPU hardware | Test NVIDIA NVENC and AMD or Intel VA-API alongside software encoding. Verify detection and behavior when a driver or encoder is unavailable. |
| Upgrade and removal | Replace the AppImage or update the Flatpak. Check settings, launcher, permissions and clip access. Verify removal leaves recordings intact and document any optional host integration to remove. |

The existing [regression and desktop checks](../development.md#checks) are the baseline. Offscreen tests use simulated devices. Reserve live capture, portal interactions and hardware checks for suitable graphical runners or documented manual release tests.
