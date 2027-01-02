# Building Klipper for development

Use this build for editing the application, debugging libobs and running tests. It uses the OBS installation on your machine. To build a self-contained download with Docker, follow [AppImage packaging](appimage.md).

## Development environment

Install the following dependencies for a native Linux build.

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

### Arch Linux and CachyOS

Install the development dependencies with pacman.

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

From the repository root, configure a debug build with the test suite enabled.

```bash
cmake -S . -B build/dev -G Ninja \
  -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build/dev --parallel 2
```

Launch from a graphical session. Keep the terminal open for OBS logs.

```bash
./build/dev/klipper-gui
```

The main targets are `recording_engine` (a static library) and `klipper-gui` (the application). Increase the parallel job count to suit your machine. If reusing a build directory configured with another generator, omit `-G Ninja` or choose a fresh build directory.

For an optimized build, use a separate directory.

```bash
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 2
```

Run the executable from its build directory, or use `cmake --install build/dev --prefix /path/to/install` to install the application and both OBS helpers. Keep generated files under the ignored `build/` directory.

## Locating OBS helpers

CMake finds the installed `obs-ffmpeg-mux` and `obs-nvenc-test` helpers and copies them beside `klipper-gui` on every build (only when their contents differ). Existing helper symlinks are replaced with a regular file. No manual symlink is needed.

If CMake cannot find a helper, locate the installed binaries.

```bash
command -v obs-ffmpeg-mux
command -v obs-nvenc-test
```

For a custom OBS installation, pass the helper paths when configuring.

```bash
cmake -S . -B build/dev \
  -DOBS_FFMPEG_MUX_EXECUTABLE=/path/to/obs-ffmpeg-mux \
  -DOBS_NVENC_TEST=/path/to/obs-nvenc-test
```

Use helpers from the same OBS installation as libobs and its plugins. `cmake --install build/dev --prefix /path/to/install` installs all three executables together, and the CI archive includes all three. Keep them together when moving the application. Compatible system OBS plugins, data, Qt, and OBS/FFmpeg shared libraries are still required. Rebuild after updating system OBS to refresh the bundled helpers.

## Checks

Run the Linux regression suite after building.

```bash
ctest --test-dir build/dev --output-on-failure --no-tests=error
```

When `dbus-run-session` is installed at configure time, CTest also tests shortcuts against a simulated portal on a private bus. The tests use Qt's offscreen platform, simulated devices and real libobs signal and procedure handlers. They exercise configuration, cleanup after partial startup, retries, concurrent output controls and asynchronous clip saves.

### Manual recording checks

Run these checks in a graphical session.

1. Deny screen sharing, check the start controls stay disabled, then retry and approve. On a Wayland portal that supports restoration, allow the selection to be remembered. Restart twice and change bitrate to check token rotation. Test **Select Screen** and **Forget Selection**, then confirm the portal asks again with remembering disabled.
2. Start and stop two recordings and confirm distinct files and playable video/audio.
3. Start the replay buffer, save a clip, and verify the resulting file after writing completes.
4. Record while the replay buffer runs and confirm both outputs work.
5. Stop both outputs, change FPS or bitrate, and verify recording after reinitialization.
6. With microphone capture disabled, change only bitrate and verify the resulting clip contains no microphone audio.
7. Test all three shortcuts with another application focused. Change one binding and confirm it updates in Settings and still works after restarting Klipper.
8. Test a failed write in a temporary output directory, then close during recording and check the console for shutdown errors.

Klipper allows one outstanding clip save. It shows the path after OBS signals completion and the file exists. If confirmation takes longer than 30 seconds, check the replay directory. Further saves wait for confirmation or a buffer restart.

## Formatting and static analysis

Open the root [CMake project](../CMakeLists.txt) in your IDE. Point clangd at `build/dev/compile_commands.json`. The [lint job](../.github/workflows/lint.yml) checks the project’s C++ sources and headers and the shell scripts used for packaging.

```bash
git ls-files -z 'src/*.cpp' 'src/*.h' 'tests/*.cpp' 'tests/*.h' |
  xargs -0 clang-format --dry-run --Werror
git ls-files -z 'packaging/*.sh' packaging/appimage/AppRun |
  xargs -0 shellcheck -x -P SCRIPTDIR -S warning
```

For clang-tidy, use a separate Clang build so GCC-specific options do not reach the analyzer. Build first to generate Qt sources and the version header.

```bash
cmake -S . -B build/lint -G Ninja -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build/lint --parallel 2
run-clang-tidy -p build/lint -j 2 -quiet -header-filter='/(src|tests)/' \
  -warnings-as-errors='bugprone-*' '(^|/)(src|tests)/.*\.cpp$'
```

See [.clang-format](../.clang-format), [.clang-tidy](../.clang-tidy) and the [test suite guide](../tests/README.md) for the checks and their scope.

## Version and build information

[CMakeLists.txt](../CMakeLists.txt) combines the numeric project version with `KLIPPER_PRERELEASE`. For example, `0.3.0` and `alpha.1` give `0.3.0-alpha.1` in a local build, CI and a rebuild from source. Use `alpha.N`, `beta.N` or `rc.N` with a positive number. Set the suffix to an empty string for a stable release. Reconfigure and inspect `build/dev/klipper-version.txt` before [tagging](distribution.md#draft-releases).

The window title and startup logs show the version, build number, and abbreviated commit hash. Open **About** for the full commit hash and working-tree state, or use **Copy build information** when reporting an issue.

GitHub Actions supplies a build number in `run.attempt` form, such as `142.1`. Local builds use `local`. A modified working tree adds `-dirty` to the displayed hash. Both tracked changes and untracked files count, while Git-ignored build files do not. Builds without Git metadata show `unknown`. Pull-request builds identify the merge commit actually checked out by CI.

CMake regenerates `generated/build_info.h` inside the build directory on each build, updating the file only when its contents change. This keeps commit information current across incremental builds without unnecessary recompilation. To supply a build number manually, configure with `-DKLIPPER_BUILD_NUMBER=142.1`. Use `-DKLIPPER_BUILD_NUMBER=local` to reset an existing build directory to local numbering.

CI trusts its checkout directory explicitly for Git calls inside the build container and enables `-DKLIPPER_REQUIRE_GIT_METADATA=ON`. A failed commit or working-tree lookup then fails the build with Git's diagnostic instead of shipping `unknown` metadata. Local builds leave this option off to support source archives without `.git` metadata.

## Troubleshooting

If CMake cannot resolve Qt or OBS, check the [native prerequisites](#development-environment) and [helper paths](#locating-obs-helpers). For capture, sound, output and desktop portal problems, see [Linux troubleshooting](linux-guide.md#troubleshooting). For the code layout, start with the [source overview](../src/README.md).
