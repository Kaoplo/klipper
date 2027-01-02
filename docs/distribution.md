# Distributing Klipper

Klipper has two Linux x86-64 builds. The AppImage bundles the recording engine. The native package uses the OBS installation on Arch Linux or CachyOS. Both have a separate corresponding-source download.

## GitHub Actions builds

Open **Actions → Build** in the repository and select a successful run for the commit you want. The [Build workflow](../.github/workflows/build.yml) runs two jobs in parallel. Each verifies and uploads its sources before uploading the application. Download the files from **Artifacts** on that run.

| Job | Application | Corresponding source | Retention |
| --- | --- | --- | --- |
| AppImage | `klipper-appimage-x86_64-<run>.<attempt>` | `klipper-appimage-source-<run>.<attempt>` | 7 days |
| Native Arch | `klipper-linux-x86_64.tar.gz` | `klipper-linux-x86_64-corresponding-source.tar.gz` | 14 days |

Choose both downloads from the same job, run and attempt. Native filenames repeat across builds. Save each run in a separate folder. **About → Copy build information** identifies the version, commit and build number.

Build, [Tests](../.github/workflows/tests.yml) and [Lint](../.github/workflows/lint.yml) run independently on every branch push, pull requests, `v*` tags and manual dispatch. Superseded runs of the same workflow and ref are cancelled. Check all three results before publishing. See the [workflow notes](../.github/workflows/README.md) for cache behavior.

## AppImage

For installation, download only the executable ZIP and follow the [Linux guide](linux-guide.md#installing-an-appimage). For distribution, extract both ZIPs into one directory. The executable ZIP includes the AppImage, its checksum, the dependency inventory and the full manifest. The source ZIP contains the tarball and its own checksum.

```bash
sha256sum --check corresponding-source.sha256
sha256sum --check SHA256SUMS
```

Stop on any mismatch. The full manifest needs the source tarball in the same directory. To reproduce the package locally, see [AppImage packaging](appimage.md). To rebuild from the download, follow BUILD.md inside the source archive.

## Native Arch Linux

Install the native runtime packages on an up-to-date Arch Linux or CachyOS desktop. See the [host requirements](development.md#arch-linux-and-cachyos) for portal and audio services.

```bash
sudo pacman -Syu --needed qt6-base glib2 obs-studio ffmpeg
tar -xzf klipper-linux-x86_64.tar.gz
./klipper-linux-x86_64/bin/klipper-gui
```

Keep the two OBS helper programs beside the GUI. The tarball also contains desktop assets, license texts, notices and `build-packages.txt`. A newer or older host OBS may have incompatible modules or libraries.

The [native collector](../packaging/native/collect.py) compares both helpers with the installed package archive, checks the Arch recipe against its build record and collects upstream and header sources. Extract the source archive to inspect `PROVENANCE.txt` and [BUILD.md](../packaging/native/BUILD.md). Compare the helper hashes using

```bash
sha256sum klipper-linux-x86_64/bin/obs-ffmpeg-mux klipper-linux-x86_64/bin/obs-nvenc-test
```

## Manual releases

1. Match the version in [CMakeLists.txt](../CMakeLists.txt), the tag and the tested commit. A tag triggers CI only. GitHub Releases are manual.
2. Check the [release matrix](#release-checks) and [license review](redistribution.md#license-review). Record the environments tested, limitations and known issues.
3. Save each binary and its matching sources before the CI artifacts expire. Verify the downloads above and test the exact files intended for release.
4. Attach the application, source archive, notices, inventory and checksums for each published build. Keep the source available with its binary. Document installation and any host dependencies in the release notes.

## Release checks

**Recorded local results for 0.2.2** — CachyOS x86-64 passed mounted startup and temporary extraction. An isolated Xvfb session exercised simultaneous recording and replay with audio disabled. The Ubuntu 24.04 builder passed relocation, linkage, offscreen Qt startup, H.264/AAC muxing, video-only remuxing and distribution verification. Two Alpine runtime builds produced identical binaries. These results cover a limited set of environments.

**Deferred manual checklist** — Record distribution and version, desktop, session type, GPU and driver, Klipper build information and outcome for each run. Prioritize clean Arch or CachyOS KDE Wayland, Ubuntu 24.04, Fedora GNOME Wayland and KDE X11. Follow with Cinnamon and Hyprland.

| Environment | Acceptance criteria |
| --- | --- |
| Clean CI environment | Inspect all binary dependencies and staged data. Verify executable permissions, Qt platform plugins, packaged FFmpeg and absence of unexpected host OBS paths. |
| Clean desktop without OBS | Launch outside the build directory and from a desktop entry. Verify effects, registered sources, software H.264, AAC, `ffmpeg_muxer` and `replay_buffer`. Record and save a replay simultaneously. Inspect the media and confirm video-only output contains no audio stream. |
| Compatibility desktops | Test the oldest supported distribution and a newer one. Cover KDE and GNOME Wayland, a session without XWayland, X11 fallback, shortcut registration after relaunch, screen denial and restoration, multitrack audio and custom directories. |
| GPU hardware | Test NVIDIA NVENC and AMD or Intel VA-API alongside software encoding. Verify detection and behavior when a driver or encoder is unavailable. |
| Upgrade and removal | Replace the AppImage or upgrade the native package. Check settings, launcher, permissions and clip access. Verify removal leaves recordings intact and document any optional host integration to remove. |

The existing [regression and desktop checks](development.md#checks) are the baseline. Offscreen tests use simulated devices. Reserve live capture, portal interactions and hardware checks for suitable graphical runners or documented manual release tests.
