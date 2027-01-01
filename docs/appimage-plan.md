# AppImage implementation plan

**Goal** — Ship one Linux x86-64 executable that can record and save replays without a separate installation of OBS Studio, Qt or FFmpeg. Preserve the native Arch development build. See the [runtime inventory and layout](linux-packaging.md#shared-runtime) and [packaging roadmap](../ROADMAP.md#packaging).

The first deliverable is a GitHub Actions artifact. Public release publication, signing, automatic updates, ARM64, Windows, Flatpak and new gaming features are separate work.

## Milestones

Milestones 1 and 2 are implemented and covered by automated tests. Milestones 3–8 remain planned. Recording on a clean machine and real desktop integration with a mounted AppImage still need verification.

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

[RuntimePaths](../src/recording_engine/core/runtime_paths.cpp) separates installation details from recording settings. The GUI selects the mode at build time so an incomplete portable installation cannot silently switch to the native search policy.

- **Native** is the default. Under `/usr`, prefer `lib/obs-modules/core` when it contains `obs-ffmpeg.so`, otherwise use `lib/obs-plugins`. Match the data directory under `share/obs`. Resolve FFmpeg from the user's search path once and use that executable for both recording and replay finalization.
- **Portable** uses `-DKLIPPER_PORTABLE=ON`. The real executable must live in `<prefix>/bin`. The installed GUI searches `$ORIGIN/../lib`. Startup checks the OBS libraries, two core effects, all six module binaries and their English locales, both helpers and FFmpeg. Internal library symlinks are supported. A link escaping the prefix fails validation. Klipper checks the loaded libobs and the two effect paths returned by libobs before starting capture.
- **Graphics** uses a separate Wayland connection for each OBS session when Qt runs on Wayland and both libobs and the build support wayland-client. Sharing Qt's connection can dispatch stale OBS keyboard callbacks after saving settings. Other builds retain the OBS platform default. Verify a real Wayland session with XWayland disabled before advertising that configuration.

Run from the repository root with the usual [native build prerequisites](../README.md#development-environment).

```bash
cmake -S . -B build/portable -G Ninja -DKLIPPER_PORTABLE=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/portable --parallel
ctest --test-dir build/portable --output-on-failure
cmake --install build/portable --prefix "$PWD/build/Klipper.AppDir/usr"
```

This switch changes discovery and startup checks only. At this milestone the install step supplies the GUI, helpers and desktop assets. Running the build-tree executable directly or launching the incomplete installation will report a runtime error. Milestones 3–5 supply the remaining dependencies and package the image. Use a separate default build directory for everyday development.

The [runtime tests](../tests/runtime_paths.cpp) use temporary directories and a stand-in FFmpeg executable. They exercise path selection and process launching independently of a graphical session. A complete package still needs checks for every shared library, shader, plugin dependency and real encoder.

## Milestone 2 — Desktop integration

1. Embed the fallback icon alongside the desktop entry. Keep the application ID `hu.pawz.klipper` consistent across Qt, the launcher and portal registration.
2. Keep installation opt-in under **Settings → Shortcuts**. Use the persistent AppImage filename for the launcher and store the menu icon outside the temporary mount. Preserve native development launchers.
3. After moving the image, start it once from its new location and offer to update an unchanged Klipper-generated entry. Preserve manually created or edited entries. Replacing an image at the same path should require no repair.
4. Test with an isolated applications directory and a simulated shortcuts portal. Cover spaces and special characters, restart, move, replacement and user edits. Repeat on a real mounted image during milestone 5.

The [launcher implementation](../src/frontend/shortcuts/desktop_launcher.cpp) uses `APPIMAGE` in portable builds. It writes `applications/hu.pawz.klipper.desktop` and installs the icon under `icons/hicolor/512x512/apps/` in the user's XDG data directory (normally `~/.local/share`). The **Update Desktop Entry** button appears only when the generated entry differs from the desired one and its stored checksum still matches. Klipper checks again when clicked. The [shortcut tests](../tests/shortcuts.cpp) use temporary executable files and a private D-Bus service.

## Milestone 3 — Private dependencies

Use Ubuntu 24.04 LTS as the initial build baseline. Build all bundled components against that baseline and check their required symbol versions. The initial candidate [OBS 33.0.3 requires FFmpeg 8.0](https://github.com/obsproject/obs-studio/blob/33.0.3/libobs/CMakeLists.txt), while [Ubuntu 24.04 supplies FFmpeg 6.1](https://packages.ubuntu.com/noble/ffmpeg). Build a compatible FFmpeg, including its command-line tool. Select a Wayland-capable Qt 6.5 or newer for the portable build.

The following scripts are planned. Record each build option and verify that Klipper links against the resulting private installation.

- `packaging/common/dependencies.sh` records source revisions, checksums and tool versions. Verify downloads and include required OBS submodules.
- `packaging/common/build-ffmpeg.sh` builds x264 and FFmpeg. Check software H.264, AAC, MP4 muxing and stream copying. Preserve applicable VA-API, HEVC and AV1 support. Exclude nonredistributable builds.
- `packaging/common/build-obs.sh` builds libobs, OpenGL, the six [selected modules](linux-packaging.md#files-to-stage), both helpers and data from one revision. Disable the Studio frontend. Compile Klipper against that installation.

## Milestone 4 — Standalone AppDir

- `packaging/appimage/Dockerfile` defines the baseline environment. `packaging/appimage/build.sh` is the proposed single entry point for local and CI builds. Install into `build/Klipper.AppDir/usr` and collect dependencies with linuxdeploy and its Qt plugin. Test the staged directory on a clean desktop without system OBS, Qt development packages or the FFmpeg command.
- `packaging/appimage/AppRun` sets package-local executable, library and Qt plugin search paths for Klipper and its helpers. Preserve arguments and working directory. Leave glibc, GPU drivers, desktop portals and audio daemons to the host.

## Milestone 5 — AppImage

- Use appimagetool to produce a Type 2 `build/appimage/Klipper-<version>-x86_64.AppImage`. Launch from an unrelated directory, move the image to a path containing spaces and repeat the launcher and shortcut checks.
- `packaging/appimage/verify.sh` inspects every binary, helper, plugin and symlink. Verify Qt XCB and Wayland support, OBS data, registered sources and outputs, codecs and license files. Use [extract-and-run](https://docs.appimage.org/user-guide/troubleshooting/fuse.html) on runners without FUSE.

## Milestone 6 — Redistribution

- `packaging/common/collect-licenses.sh` collects applicable texts, notices, build inputs and corresponding source for distributed components. Retain the exact source for each downloadable artifact.
- Include the dependency inventory, checksums, patches, configuration options and build scripts. Verify the source archive can reproduce the packaged configuration before distributing binaries.

## Milestone 7 — GitHub Actions

Add `.github/workflows/appimage.yml` alongside the existing workflow. Run on pull requests, pushes to `main` and the development branch `kaoplo/distribution`, version tags and manual dispatch. Keep permissions read-only. Cache the private dependency prefix by architecture, environment, source pins, build scripts, patches and options. Always rebuild Klipper from the checked-out revision with the CI build number and commit metadata.

Upload the AppImage, `Klipper-<version>-corresponding-source.tar.xz`, `Klipper-<version>-dependencies.txt` and `SHA256SUMS` together. Defer public release automation until the [release checks](linux-packaging.md#release-checks) pass.

## Milestone 8 — Distribution documentation

Document the local build command, installation, launcher repair and removal, host services, FUSE troubleshooting and known limitations. Record tested versions and outcomes in the packaging guide and update the roadmap only for verified checks.

Prioritize clean Arch or CachyOS KDE Wayland, Ubuntu 24.04 and Fedora GNOME Wayland, and KDE X11. Extend coverage to Cinnamon and Hyprland. On real hardware, verify NVENC, VA-API and x264, screen restoration and denial, shortcuts during gameplay, audio tracks, video-only output, concurrent recording and repeated replay saves. Verify settings and clips survive package moves and upgrades.
