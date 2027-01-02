# Building and using Klipper on Linux

For AppImage release candidates, follow the [redistribution and verification guide](redistribution.md).

## Installing an AppImage

Download the `klipper-appimage-x86_64-<run>.<attempt>` artifact from a successful [Build workflow](../.github/workflows/build.yml) run. Extract the ZIP into its own directory. The source download is optional for installation. Run the following in that directory, substituting your version.

```bash
sha256sum --check Klipper-0.2.2-x86_64.AppImage.sha256
install -Dm755 Klipper-0.2.2-x86_64.AppImage "$HOME/Applications/Klipper.AppImage"
"$HOME/Applications/Klipper.AppImage"
```

Stop if a checksum fails. The install step restores the executable bit and gives the launcher a stable path. In **Settings → Shortcuts**, choose **Install Desktop Entry** if offered. Approve the shortcut and screen selection prompts.

- **Update** by quitting Klipper, checking the new download and repeating the install command at the same path. Keep the previous image until you have checked recording and replay.
- **Repair** a moved launcher by opening the new file directly and choosing **Update Desktop Entry**. Klipper preserves custom launchers. See [global shortcuts](#global-shortcuts) for native installs.
- **Remove** by quitting Klipper and deleting the image. Under `${XDG_DATA_HOME:-$HOME/.local/share}`, inspect `applications/hu.pawz.klipper.desktop`. Remove it only if its Exec line points to that image. Remove `icons/hicolor/512x512/apps/hu.pawz.klipper.png` only if no other installation uses it. Leave settings and recordings in place.

The x86-64 package includes OBS, FFmpeg and Qt. Graphics drivers and capture services come from the desktop. On Wayland, check PipeWire, the desktop portal and its desktop-specific backend. Audio capture requires a PulseAudio-compatible server. Hardware encoder availability depends on the GPU and driver. If FUSE mounting fails, check access to `/dev/fuse` and the presence of `fusermount3` or `fusermount`, or use the extraction command below.

## Testing a local AppImage

Follow the [AppImage build instructions](appimage-plan.md#milestone-5--appimage) to create the image and its SHA-256 file. From the repository root, run the following commands. Substitute the version in your build if it differs.

```bash
cd build/appimage/dist
sha256sum --check Klipper-0.2.2-x86_64.AppImage.sha256
chmod +x Klipper-0.2.2-x86_64.AppImage
./Klipper-0.2.2-x86_64.AppImage
```

For temporary extraction without FUSE, run this from the same directory.

```bash
./Klipper-0.2.2-x86_64.AppImage --appimage-extract-and-run
```

For startup diagnostics, add `--check-runtime` to validate bundled files or `--check-obs` to initialize OBS and check capture sources, encoders and outputs. Both commands exit before recording. See [global shortcuts](#global-shortcuts) for launcher installation and relocation.

## Development environment

You need:

| Dependency | Purpose |
| --- | --- |
| GCC or Clang with C++17 support | C++ compiler, including `std::filesystem` |
| CMake 3.19 or newer | Project configuration |
| Ninja or Make | Build execution |
| Qt 6 development files with Widgets and D-Bus | GUI and automatic Qt meta-object generation |
| libobs headers and library | Recording engine |
| OBS plugins, graphics module, data files, and helpers (`obs-ffmpeg-mux`, `obs-nvenc-test`) | Runtime capture, encoding, and file output |
| pkg-config and GLib development files | Linux GLib event loop used for portal integration |

The Linux regression tests also require Qt 6 Test. Use `-DBUILD_TESTING=OFF` for an application-only build. Native development builds use system dependencies. The separate AppImage scripts download pinned sources and packaging tools.

### Arch Linux / CachyOS

Install the development dependencies:

```bash
sudo pacman -Syu --needed base-devel git cmake ninja pkgconf dbus qt6-base glib2 wayland simde obs-studio ffmpeg
```

Arch's native OBS package includes the libobs headers, runtime plugins, and helper executables. See the [package file list](https://archlinux.org/packages/extra/x86_64/obs-studio/files/) for installed paths.

For native Wayland rendering, install the wayland-client development files before configuring CMake. For Wayland capture, use a working PipeWire session and `xdg-desktop-portal` with the backend appropriate to your desktop. OBS lists desktop portal implementations as dependencies for Wayland capture in its [Arch package information](https://archlinux.org/packages/extra/x86_64/obs-studio/). Desktop and microphone audio also need a PulseAudio-compatible service, such as `pipewire-pulse`.

### Other Linux distributions

Install equivalent compiler, CMake, Qt 6 Widgets and D-Bus, GLib, libobs development, and native OBS runtime packages through your distribution. A Flatpak OBS installation alone does not provide the host development environment expected by this build.

Native builds use `/usr/lib/obs-modules/core` and `/usr/share/obs/obs-modules/core` when the core FFmpeg plugin is present there. Otherwise they use `/usr/lib/obs-plugins` and `/usr/share/obs/obs-plugins`. [RuntimePaths](../src/recording_engine/core/runtime_paths.cpp) handles discovery separately from recording settings.

Keep `KLIPPER_PORTABLE` off for normal development.

The compiler must be able to resolve `<obs/obs.h>`, and CMake must find the `obs` library. For a custom Qt installation, pass `-DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/compiler` when configuring. The build currently locates libobs with `find_library`, so custom OBS installations may also need `-DOBS_INCLUDE_DIR=/path/to/include` and `-DOBS_LIB=/absolute/path/to/libobs.so`.

## Build

Run from the repository root:

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build --parallel 2
```

The targets are `recording_engine` (a static library) and `klipper-gui` (the application). Increase the parallel job count to suit your machine. If reusing a build directory configured with another generator, omit `-G Ninja` or choose a fresh build directory.

For an optimized build, use a separate directory:

```bash
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --parallel 2
```

Run the executable from its build directory, or use `cmake --install build --prefix /path/to/install` to install the application and both OBS helpers. Extra build directories such as `build-release/` are not currently covered by `.gitignore`; keep their generated files out of commits.

## GitHub Actions builds

The [three workflows](appimage-plan.md#milestone-7--github-actions) run on pushes to every branch, pull requests, version tags starting with `v` and manual dispatch. Tags do not publish releases.

The [Build workflow](../.github/workflows/build.yml) runs the native and AppImage jobs in parallel. The AppImage job provides two downloads for seven days. Use the same run and attempt for both.

- `klipper-appimage-x86_64-<run>.<attempt>` contains the [executable](#installing-an-appimage), its checksum, the dependency inventory and the full `SHA256SUMS` manifest.
- `klipper-appimage-source-<run>.<attempt>` contains the corresponding source tarball and its checksum. Extract the ZIP and run `sha256sum --check corresponding-source.sha256`. To verify the complete set, extract both ZIPs into the same directory and run `sha256sum --check SHA256SUMS`.

The native Arch Linux x86-64 job uploads `klipper-linux-x86_64.tar.gz`, retained for 14 days. Download it from the run's **Artifacts** section in GitHub Actions, then extract and run it:

```bash
tar -xzf klipper-linux-x86_64.tar.gz
cd klipper-linux-x86_64/bin
./klipper-gui
```

The archive includes the application executable, the `obs-ffmpeg-mux` and `obs-nvenc-test` helpers, artwork, the README, license texts, [third-party notices](../THIRD_PARTY_NOTICES.md) and a `build-packages.txt` inventory of the build environment. The tar archive preserves executable permissions.

This is a dynamically linked development build for an up-to-date Arch Linux/CachyOS system. Install the runtime packages (`qt6-base`, `glib2`, and `obs-studio`) and configure capture services as described above; shared libraries and OBS plugins are not bundled. Other distributions may have incompatible library versions. The container uses rolling Arch packages, with the exact versions recorded in each artifact. The separate [Tests workflow](../.github/workflows/tests.yml) runs offscreen regression tests. Live desktop tests and source collection for the native OBS helpers remain follow-up work.

## Run

Use a terminal inside your graphical desktop session:

```bash
cd build
./klipper-gui
```

Klipper uses the desktop theme icon when available and includes a fallback icon that works from any directory. For the release build, use `build-release/` instead. Keep the terminal open to see OBS initialization and error logs.

1. Approve the screen-sharing portal dialog and select a screen or window when prompted. The start controls wait for an active source with nonzero dimensions. If sharing is denied or remains pending, use **Retry Capture**.
2. Click **Start Recording** to record to a file, then **Stop Recording** to finish it.
3. Click **Start Replay Buffer**, allow footage to accumulate, then **Save Clip** to write recent footage to disk.
4. Stop the replay buffer when finished. Recording and buffering can run simultaneously.

### Global shortcuts

Klipper requests these shortcuts automatically at launch. Approve the desktop prompt if one appears.

| Default | Action |
| --- | --- |
| `Alt+F9` | Start or stop recording |
| `Alt+F10` | Save an instant replay while the buffer is running |
| `Alt+Shift+F10` | Turn instant replay on or off |

**Settings → Shortcuts** shows the bindings your desktop assigned. Use **Configure Shortcuts** on portals supporting version 2 or later, or edit the bindings in your desktop settings. Desktop changes take effect immediately and persist independently of Klipper’s Save and Cancel buttons.

If registration fails or a binding is missing, the tab shows a warning. Each affected default works only while the main window has focus. Check that your desktop portal backend provides GlobalShortcuts and use **Retry Registration** after resolving an error.

When running directly from a build directory, the portal may be missing the `hu.pawz.klipper` desktop entry. Choose **Install Desktop Entry** in **Settings → Shortcuts** to create a per-user launcher pointing to the current executable and retry registration. The launcher depends on the executable staying in that location.

In an AppImage build, **Install Desktop Entry** points to the image itself. After moving or renaming it, launch the image directly and choose **Settings → Shortcuts → Update Desktop Entry**. Replacing it at the same path requires no update. Klipper leaves custom and edited entries alone.

For a permanent installation, install the launcher, icon and binaries together. For a local install, ensure `~/.local/bin` is on your desktop session’s PATH and run the following after building.

```bash
cmake --install build --prefix "$HOME/.local"
```

### Output paths and defaults

The GUI uses your system's configured Videos directory (typically `~/Videos` on Linux), with a fallback to `~/Videos`. It creates the `Klipper` and `Klipper/Replays` subdirectories automatically and reports directory-creation errors in the window.

| Setting | Default |
| --- | --- |
| Recording path template | `<Videos>/Klipper/Rekording-%CCYY-%MM-%DD %hh-%mm-%ss.mp4` |
| Replay directory | `<Videos>/Klipper/Replays` |
| Replay filename template | `Klip-%CCYY-%MM-%DD %hh-%mm-%ss.mp4` |
| Replay length | 30 seconds |
| Output video | 1080 pixels high or native if lower, 60 FPS |
| Video encoder | `obs_x264`, 10,000 kbps |
| Audio encoder | `ffmpeg_aac`, 128 kbps, 48 kHz stereo |
| Desktop audio / microphone | Enabled / disabled |

Recording filenames use OBS date/time placeholders, for example `Rekording-2026-09-08 14-30-00.mp4`. Existing names receive a suffix such as ` (2)` before the extension. Both templates include the `.mp4` extension.

### Applying settings

Stop recording and replay buffering before opening **Settings**. **Save** checks that the directories are writable and restarts the engine if recording preferences have changed. You may need to approve screen sharing again. Klipper stores successfully applied preferences using QSettings, normally in `~/.config/klipper/klipper.conf`. If initialization fails, it tries the previous settings. **Retry with Defaults** can recover from a failed launch. **Restore Defaults** changes the dialog only until you save.

#### Screen selection on Wayland

With PipeWire capture, **Settings → Video → Screen Capture** offers three controls.

- **Remember screen selection** is enabled by default. Klipper asks the desktop portal to reuse the previous selection at startup and when applying settings. Your desktop may still ask for confirmation.
- **Select Screen** requests a fresh selection when you click **Save**. Leave remembering enabled to keep the new selection.
- **Forget Selection** turns off remembering and removes Klipper's local token on **Save**. It does not revoke permissions in your desktop settings. **Cancel** discards pending changes.

If the portal returns a restore token, Klipper stores it in the owner-only QSettings file under `Capture/restoreToken`. The token is plaintext. Redact it before sharing the file. Klipper discards a submitted token and saves a replacement when the portal issues one. If sharing is cancelled, use **Retry Capture** to request a fresh selection. X11 capture does not use these controls.

#### Video

The primary display sets the base resolution. Select a smaller output size to downscale while keeping the aspect ratio, with dimensions rounded to even pixels. Frame rate, video bitrate and per-track audio bitrate apply to both outputs.

The video encoder menu shows a curated selection from the installed OBS plugins. It hides internal, deprecated and duplicate variants. Both recording and replay use the same choice.

- **Automatic (H.264)** tries NVIDIA NVENC, then VA-API, then CPU x264 during encoder initialization. Only registered candidates are tried. It does not switch encoders mid-recording.
- **GPU** options show the backend and codec, such as **VA-API HEVC (GPU)**. Klipper prefers texture input where available. Hardware and driver support can still affect startup.
- **CPU** options include **x264 H.264 (CPU)**, the default, and **SVT-AV1 (CPU)** when available. CPU AV1 can be demanding during gameplay.

#### Audio

Enable desktop and microphone capture independently and select a device or **System Default** for each. The microphone is off by default. Saving with it enabled also enables it on future launches. Reopen settings to refresh device lists.

| Mode | Track 1 | Track 2 | Track 3 |
| --- | --- | --- | --- |
| Single track | Desktop + microphone | — | — |
| Separate tracks | Desktop | Microphone | — |
| Mixed and separate tracks | Desktop + microphone | Desktop | Microphone |

One enabled input produces a single track. When both are disabled, Klipper captures no audio sources. OBS requires an audio encoder, so Klipper uses the `ffmpeg` executable to remove the silent track when each file closes. This copies the video without re-encoding and temporarily needs space for a second copy. If the copy fails, the original MP4 remains available.

#### Output

Use **Browse** or enter absolute paths, including paths starting with `~/`. Each directory and template is independent. Use `%CCYY`, `%MM`, `%DD`, `%hh`, `%mm` and `%ss` to insert date and time components. The preview updates as you type.

Replay length ranges from 1 to 3600 seconds. The estimated memory usage depends on duration, bitrates and track count. The buffer size limit allows 25% headroom with a 16 MB minimum. Actual length depends on keyframes, available footage and encoded size.

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| CMake cannot find Qt or reports a missing `Qt6::Widgets` target | Install Qt 6 development files, or set `CMAKE_PREFIX_PATH` to the Qt installation. |
| `<obs/obs.h>` or the OBS library is missing | Install host libobs development files and check include/library paths. |
| Plugin directory missing, encoder creation fails, or no capture source is available | Check configured plugin paths and the registered source/encoder types printed at startup. Keep libobs and its plugins from a compatible installation. |
| OBS cannot open a display or reset video | Run within a graphical desktop session with working graphics drivers. A headless shell is insufficient for normal operation. |
| Blank capture or no portal prompt | Check PipeWire and your desktop portal backend, then approve screen sharing before starting recording. |
| No desktop audio | Check the default output device and PulseAudio-compatible audio service. Audio-source creation failures are logged but do not necessarily abort initialization. |
| Recording or replay output fails | Check directory permissions, available storage, the `obs-ffmpeg` plugin, and mux-helper availability. |

CMake finds the installed `obs-ffmpeg-mux` and `obs-nvenc-test` helpers and copies them beside `klipper-gui` on every build (only when their contents differ). Existing helper symlinks are replaced with a regular file. No manual symlink is needed.

If CMake cannot find a helper, locate the installed binaries:

```bash
command -v obs-ffmpeg-mux
command -v obs-nvenc-test
```

For a custom OBS installation, pass the helper paths when configuring:

```bash
cmake -S . -B build \
  -DOBS_FFMPEG_MUX_EXECUTABLE=/path/to/obs-ffmpeg-mux \
  -DOBS_NVENC_TEST=/path/to/obs-nvenc-test
```

Use helpers from the same OBS installation as libobs and its plugins. `cmake --install build --prefix /path/to/install` installs all three executables together, and the CI archive includes all three. Keep them together when moving the application. This bundles the helper executables only; compatible system OBS plugins, data, Qt, and OBS/FFmpeg shared libraries are still required. Rebuild after updating system OBS to refresh the bundled helpers.

## Source layout

```text
CMakeLists.txt                  Build targets and dependencies
src/frontend/                  Qt application, main window, settings, worker thread
src/recording_engine/
  recording_engine.h/.cpp      Public engine entry point and lifecycle
  config/                      RecordingConfig defaults
  core/                        libobs lifecycle, GLib loop, plugin loading
  capture/                     Screen and audio source creation
  encoding/                    Video/audio encoder factories
  output/                      File recording and replay-buffer outputs
src/main.cpp                   Older engine demo; not a current CMake target
assets/                        Application artwork
.clang-tidy                    Static-analysis configuration
```

`MainWindow` queues engine operations to `EngineWorker` on a dedicated `QThread`. `RecordingEngine` owns the OBS context, capture sources, shared encoders, and both outputs. Changes to capture or encoding belong in the engine; GUI behavior belongs in `src/frontend/`.

When using the engine without the GUI, set nonzero base capture dimensions and create the replay directory before calling `initialize()`. The older `src/main.cpp` demo does not currently supply those dimensions.

## Validation and build information

### Version and build information

The application version comes from `project(... VERSION ...)` in `CMakeLists.txt`. Update that value intentionally for a release and tag the corresponding commit, for example `v0.1.0`.

The window title and startup logs show the version, build number, and abbreviated commit hash. Open **About** for the full commit hash and working-tree state, or use **Copy build information** when reporting an issue.

GitHub Actions supplies a build number in `run.attempt` form, such as `142.1`. Local builds use `local`; a modified working tree adds `-dirty` to the displayed hash. Both tracked changes and untracked files count, while Git-ignored build files do not. Builds without Git metadata show `unknown`. Pull-request builds identify the merge commit actually checked out by CI.

CMake regenerates `generated/build_info.h` inside the build directory on each build, updating the file only when its contents change. This keeps commit information current across incremental builds without unnecessary recompilation. To supply a build number manually, configure with `-DKLIPPER_BUILD_NUMBER=142.1`; use `-DKLIPPER_BUILD_NUMBER=local` to reset an existing build directory to local numbering.

CI trusts its checkout directory explicitly for Git calls inside the build container and enables `-DKLIPPER_REQUIRE_GIT_METADATA=ON`. A failed commit or working-tree lookup then fails the build with Git's diagnostic instead of shipping `unknown` metadata. Local builds leave this option off to support source archives without `.git` metadata.

### Checks

Run the Linux regression suite after building:

```bash
ctest --test-dir build --output-on-failure
```

When `dbus-run-session` is installed at configure time, CTest also tests shortcuts against a simulated portal on a private bus. The tests use Qt's offscreen platform, simulated devices and real libobs signal and procedure handlers. They exercise configuration, cleanup after partial startup, retries, concurrent output controls and asynchronous clip saves. Use a graphical session to check the actual media:

1. Deny screen sharing, check the start controls stay disabled, then retry and approve. On a Wayland portal that supports restoration, allow the selection to be remembered. Restart twice and change bitrate to check token rotation. Test **Select Screen** and **Forget Selection**, then confirm the portal asks again with remembering disabled.
2. Start and stop two recordings; confirm distinct files and playable video/audio.
3. Start the replay buffer, save a clip, and verify the resulting file after writing completes.
4. Record while the replay buffer runs and confirm both outputs work.
5. Stop both outputs, change FPS or bitrate, and verify recording after reinitialization.
6. With microphone capture disabled, change only bitrate and verify the resulting clip contains no microphone audio.
7. Test all three shortcuts with another application focused. Change one binding and confirm it updates in Settings and still works after restarting Klipper.
8. Test a failed write in a temporary output directory, then close during recording and check the console for shutdown errors.

Klipper allows one outstanding clip save. It shows the path after OBS signals completion and the file exists. If confirmation takes longer than 30 seconds, check the replay directory. Further saves wait for confirmation or a buffer restart.

For development, open the root CMake project in your IDE or use `build/compile_commands.json` with clangd. The [Lint workflow](../.github/workflows/lint.yml) checks all project C++ sources and headers against [.clang-format](../.clang-format). It uses Clang to generate the compilation database for [.clang-tidy](../.clang-tidy). Enabled bugprone diagnostics fail the job. Other tidy recommendations are advisory. ShellCheck fails on warnings and errors in the packaging scripts and AppRun. Keep changes focused, describe how they were validated, and include relevant console logs and environment details when reporting capture or encoding failures.

Windows support needs further work before build instructions can be provided: current branches include a misspelled capture variable, a missing semicolon in audio capture, and platform-specific path handling to resolve. Hardware encoder modules may be loaded, but the default encoder is x264.
