# Packaging Klipper for Linux

**Proposal for Linux x86-64** · Based on Klipper 0.2.2 at `4eb1db2` and the installed OBS 33.0.3 runtime. Neither portable format has been built or tested yet.

The goal is to let someone download Klipper, record a screen and save a replay **without installing OBS Studio**. Start with an AppImage while the game and VR integrations are being designed. Use the same dependency versions and installation layout for a later Flatpak.

The [AppImage plan](appimage-plan.md) tracks the eight implementation milestones. See the [packaging roadmap](../ROADMAP.md#packaging) for overall progress. See [Flatpak and planned features](flatpak-compatibility.md) for the risks behind this recommendation.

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

The [Arch CI workflow](../.github/workflows/build.yml) builds against rolling system packages, runs CTest and uploads a development tarball. The [CMake install rules](../CMakeLists.txt) already put `klipper-gui`, `obs-ffmpeg-mux` and `obs-nvenc-test` together in `bin/` and install a desktop entry and icon. The archive adds artwork, a README and a build package inventory. It still needs compatible host libraries, OBS modules and data.

Keep this job for fast native development checks. Build each portable package in its own target environment. A list of installed Arch packages is useful for debugging, but includes build tools and says little about modules loaded at runtime.

## Shared runtime

### Build a matching set of components

Start with [OBS 33.0.3](https://github.com/obsproject/obs-studio/tree/33.0.3) as a candidate. Pin a reviewed commit, its required submodules and archive checksums. Build the headers, core library, graphics backend, modules, helpers and data together. Compile Klipper against that installation. Pin compatible FFmpeg and x264 sources and record all flags and patches.

These are candidate OBS CMake options for [the frontend](https://github.com/obsproject/obs-studio/blob/33.0.3/frontend/CMakeLists.txt) and [core modules](https://github.com/obsproject/obs-studio/blob/33.0.3/plugins/CMakeLists.txt).

```text
-DENABLE_FRONTEND=OFF
-DENABLE_CORE_MODULES=ON
-DENABLE_PIPEWIRE=ON
-DENABLE_NVENC=ON
```

Check the configure summary and installed files. These switches alone do not select exactly six modules. Disable unused features where supported and stage an explicit list of outputs. Omit the Studio GUI, browser, scripting, WebSocket server, virtual camera, streaming services and unrelated sources. Some upstream submodules may still be necessary at configure time.

### Files to stage

The [runtime configuration](../src/recording_engine/core/runtime_paths.cpp) selects six Linux modules. The [module loader](../src/recording_engine/core/module_loader.cpp) opens each by filename and passes a matching data directory. Scanning the GUI's linked libraries alone will miss them.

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
| `ffmpeg` | Separate command-line program. [EngineWorker](../src/frontend/engine_worker.cpp) checks for it and [video-only finalization](../src/recording_engine/output/video_only.cpp) uses it to remove the silent track. |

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

1. Resolve the installation prefix from the running executable or explicit package configuration. Use the [portable paths](../src/recording_engine/core/runtime_paths.cpp) for packaged builds. Keep the system paths for native development. Report missing package files instead of quietly mixing in a host OBS installation.
2. Keep the core effects in the [location libobs searches relative to its executable](https://github.com/obsproject/obs-studio/blob/33.0.3/libobs/obs-nix.c). Verify the graphics module, helper dependencies and FFmpeg command resolve from the intended locations when launched from any directory.
3. Keep `hu.pawz.klipper` consistent across Qt, portal registration, launcher, icons and AppStream metadata. Confirm control of the reverse-DNS domain before publication. Embed an icon fallback in Qt resources to replace the working-directory-dependent path in [MainWindow](../src/frontend/main_window.cpp).
4. Verify native Wayland rendering before limiting X11 access. The reviewed libobs defaults to X11/EGL. Klipper selects Wayland when Qt and OBS expose the required interfaces. Check the [OBS platform and display API](https://github.com/obsproject/obs-studio/blob/33.0.3/libobs/obs-nix-platform.h) against Qt's active display before initializing video. Test with XWayland disabled. A successful PipeWire prompt alone does not establish that rendering works.

## AppImage build

Choose the oldest Linux baseline to support and build Klipper and its bundled libraries against it. A binary built on rolling Arch may require a newer glibc than an older LTS desktop provides. Follow the [AppImage compatibility guidance](https://docs.appimage.org/reference/best-practices.html).

1. Install the shared tree under `Klipper.AppDir/usr`. Put `AppRun`, the desktop file and the matching icon at the AppDir root.
2. Stage the dynamically loaded OBS files explicitly. Use [linuxdeploy](https://docs.appimage.org/packaging-guide/from-source/linuxdeploy-user-guide.html) and its [Qt plugin](https://github.com/linuxdeploy/linuxdeploy-plugin-qt) to collect dependencies and Qt integrations. Check library search paths for the helpers as well as the GUI.
3. Have `AppRun` expose the packaged binaries and plugins to Klipper, including `ffmpeg`. Build the image with [appimagetool](https://github.com/AppImage/appimagetool). Test both the staged tree and the mounted image.
4. When [installing a desktop launcher](../src/frontend/shortcuts/global_shortcuts.cpp), use the persistent [`APPIMAGE` path](https://docs.appimage.org/packaging-guide/environment-variables.html). The executable inside `APPDIR` disappears when unmounted. Check shortcuts after a restart and provide a way to repair a launcher after moving the image.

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

## GitHub Actions and releases

Keep packaging recipes usable locally. A proposed layout is `packaging/common/` for dependency pins and license collection, `packaging/appimage/` for AppRun and staging, and `packaging/flatpak/` for the manifest and dependency modules. Add each packaging workflow when its format is ready.

| Trigger | Work |
| --- | --- |
| Pull request | Retain the native build and CTest. Validate affected recipes and run package checks with read-only permissions. |
| Push to the default branch | Build enabled packages, run smoke tests and upload development artifacts with notices and corresponding source. |
| Manual dispatch | Rebuild a selected format for compatibility testing. |
| Version tag such as `v0.3.0` | Verify tag and project version, build and test each enabled format, then upload the tested artifacts. Enable [GitHub Release](https://cli.github.com/manual/gh_release_create) publication after desktop validation. |

Use separate build environments for the AppImage baseline and Flatpak SDK. Cache dependency builds by architecture, environment, source revisions, patches and options. Preserve the commit and CI run/attempt in the [build metadata](../cmake/GenerateBuildInfo.cmake). Provide verified checkout metadata explicitly when the sandbox receives a source archive without `.git`.

The proposed `appimage.yml` job runs the staging script and uploads the finished image. For `package-flatpak.yml`, the [Flatpak builder action](https://github.com/flatpak/flatpak-github-actions) can build, test and upload the bundle. This example step assumes a checkout and a runner configured with the matching SDK.

```yaml
- name: Build Klipper Flatpak
  uses: flatpak/flatpak-github-actions/flatpak-builder@v6
  with:
    manifest-path: packaging/flatpak/hu.pawz.klipper.yml
    bundle: Klipper-x86_64.flatpak
    cache: true
    run-tests: true
```

Grant `contents: write` only to the release job. Include Klipper's [license](../LICENSE) in each package. Publish versioned binaries, SHA-256 checksums, third-party notices, a dependency inventory such as SPDX and the corresponding source archive. Keep matching source accessible for distributed development builds too.

### Release checks

| Environment | Acceptance criteria |
| --- | --- |
| Clean CI environment | Inspect all binary dependencies and staged data. Verify executable permissions, Qt platform plugins, packaged FFmpeg and absence of unexpected host OBS paths. |
| Clean desktop without OBS | Launch outside the build directory and from a desktop entry. Verify effects, registered sources, software H.264, AAC, `ffmpeg_muxer` and `replay_buffer`. Record and save a replay simultaneously. Inspect the media and confirm video-only output contains no audio stream. |
| Compatibility desktops | Test the oldest supported distribution and a newer one. Cover KDE and GNOME Wayland, a session without XWayland, X11 fallback, shortcut registration after relaunch, screen denial and restoration, multitrack audio and custom directories. |
| GPU hardware | Test NVIDIA NVENC and AMD or Intel VA-API alongside software encoding. Verify detection and behavior when a driver or encoder is unavailable. |
| Upgrade and removal | Replace the AppImage or update the Flatpak. Check settings, launcher, permissions and clip access. Verify removal leaves recordings intact and document any optional host integration to remove. |

The existing [regression and desktop checks](../README.md#checks) are the baseline. Offscreen tests use simulated devices. Reserve live capture, portal interactions and hardware checks for suitable graphical runners or documented manual release tests.
