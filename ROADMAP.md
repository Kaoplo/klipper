# Klipper roadmap

Klipper 1.0 focuses on making recording and replay settings easier to control, especially while a game is running. The longer-term ideas below are open for exploration and have no target release.

## Version 1.0

### Priority 1 — Address the codebase analysis findings

Implemented the improvement plan from the [codebase analysis](docs/archive/analysis.md). See the [regression tests and desktop checks](docs/development.md#checks) for verification.

- [x] Preserve microphone and encoder choices when saving settings.
- [x] Release resources after failed startup so users can retry safely.
- [x] Keep controls in sync with recording and replay activity.
- [x] Confirm capture readiness and clip saves before reporting success.
- [x] Add regression tests to CI and simplify the build configuration.

### Completed

- [x] Update the project documentation.
- [x] Bundle `obs-ffmpeg-mux` with Klipper so users no longer need to place the helper beside the executable manually.
- [x] Create a new, uniquely named file each time a recording starts, just as each saved replay gets its own file.
- [x] Let users choose the recording directory and customize filenames using the same template syntax as replay clips.
- [x] Use the primary monitor's resolution as the capture size and let users select a lower output resolution to downscale recordings.
- [x] Save device choices, track mode, video settings, output paths and replay length across launches.
- [x] Remember the PipeWire screen selection using the desktop portal restore token where supported.
- [x] Support global shortcuts for recording, saving clips and toggling instant replay through the desktop portal.

#### Multitrack audio

- [x] Let users record microphone and desktop audio on separate tracks for independent editing.
- [x] Offer a three-track preset that makes clips easy to watch immediately while preserving separate audio for editing.

| Track | Audio | Purpose |
| --- | --- | --- |
| 1 | Desktop and microphone mix | Hear both sources during normal playback |
| 2 | Desktop only | Edit desktop audio independently |
| 3 | Microphone only | Edit commentary independently |

### In testing

- [x] **Video encoding** — Test encoder selection for H.264, HEVC and AV1, including NVIDIA NVENC on supported hardware.

### Planned

- [ ] Refresh the main window and settings UI to make recording controls and replay status easier to find.
- [ ] Create a custom Klipper theme with consistent colors, typography, spacing and widget styles across native and portable builds.
- [ ] Offer separate options to start Klipper at login and automatically start instant replay.
- [ ] Deliver a Linux build that works without a separate OBS installation. See the [packaging plan](#packaging).

### Overlay

- [ ] Draw an overlay over the monitor with Wayland
- [ ] Draw on overlay over the monitor with X11
- [ ] Hook into a fullscreen game and draw the overlay over the game

#### Overlay features

- [ ] Toggle recording and instant replay
- [ ] Configure quick settings: Audio, replay length, bitrate, framerate, etc
- [ ] A constant (toggleable) icon in one of the monitor corner that shows recording/instant replay, and mic enabled statuses
- [ ] Clip library, with the ability to quickly view a clip

## Packaging

The proposed sequence starts with a Linux x86-64 AppImage to test native gaming integrations. Reuse the same OBS sources and installation layout for Flatpak. The later phases cover longer-term features and can proceed independently of the first release.

### Phase 1 — Portable native release

See the [AppImage packaging guide](docs/appimage.md) and [distribution guide](docs/distribution.md).

- [x] License Klipper under [`GPL-3.0-or-later`](README.md#license).
- [x] Review [contributor and artwork ownership](docs/redistribution.md#ownership-and-artwork) and the license terms of the current bundled dependencies.
- [x] Include Kaoplo's [editable Inkscape icon](assets/klipper.svg) in both corresponding-source archives.
- [ ] Recheck actual release inputs against the [license review](docs/redistribution.md#license-review), including the Arch OBS package label and the license grants for the linked code.
- [x] Include OBS credits, [third-party notices](THIRD_PARTY_NOTICES.md) and license texts in the repository and native CI archive.
- [x] Show offline credits, notices and license texts in About.
- [x] Generate and verify an [AppImage distribution bundle](docs/redistribution.md) with corresponding sources, package notices and checksums.
- [x] Compile the AppImage runtime and its static libraries from pinned sources in Alpine. Verify the embedded runtime and retain the linker map and build inputs.
- [x] Collect [matching OBS sources, submodules, build records and Arch packaging changes](packaging/native/collect.py) for both native helpers and upload them with Klipper source.
- [x] Pin OBS, FFmpeg, x264 and required headers. Build the six OBS modules without the Studio frontend, verify private linkage and test H.264/AAC muxing and video-only remuxing.
- [x] Separate native and portable runtime discovery. Test relocatable OBS paths, bundled helpers and FFmpeg selection.
- [x] Embed the icon fallback and support installing and updating AppImage launchers. Test moves, replacements and custom entries against a simulated portal.
- [ ] Verify the OBS graphics backend on Wayland without XWayland.
- [x] Stage libobs, its OpenGL backend, the six selected Linux modules, effects, translations, both helpers, the FFmpeg command, Qt plugins and required shared libraries.
- [x] Generate a versioned Type 2 AppImage and SHA-256 checksum. Test mounted startup, extraction, recording and replay.
- [ ] Verify compatibility on the oldest supported Linux desktop. Use a stable launcher path and verify desktop integration and global shortcuts after restart.
- [x] Add [Build, Tests and Lint workflows](docs/distribution.md#github-actions-builds) for all branches, pull requests, version tags and manual runs. Cache private dependencies and preserve build metadata.
- [x] Document [AppImage installation, updates, removal and troubleshooting](docs/linux-guide.md#installing-an-appimage).
- [ ] Verify all three hosted workflows, a cache hit on a subsequent build and both binary and source downloads for each build.
- [ ] **Deferred** — Run the [manual desktop checks](docs/distribution.md#release-checks) on clean systems without OBS. Cover KDE and GNOME Wayland, X11, software and hardware encoding, simultaneous recording and replay, multitrack audio, video-only output and custom folders.
- [x] Prepare [draft releases](docs/distribution.md#draft-releases) from matching version tags after both packages, Tests and Lint succeed.
- [ ] Review the first hosted draft, verify the release assets and publish manually.

### Phase 2 — Desktop and gaming features

Use the [Flatpak compatibility assessment](docs/archive/flatpak-compatibility.md) to distinguish desktop constraints from packaging issues.

- [ ] Implement and test background startup, automatic replay and recovery when screen sharing needs approval. Show whether replay is actually running.
- [ ] Prototype a click-through Wayland indicator and interactive menu, provide a fallback without layer-shell and implement an X11 overlay.
- [ ] Test fullscreen focus, pointer capture, Gamescope, multiple monitors and quick settings while recording. Check whether indicators and playback appear in saved footage.
- [ ] Prototype PipeWire application audio routing for a game, chat and microphone. Verify separate tracks, reconnection and normal playback.

### Phase 3 — Optional game and VR integration

- [ ] Share confirmed recording, replay, microphone and clip-save state across the desktop UI and overlays. Define a restricted local interface for external companions.
- [ ] Prototype optional in-game rendering. Test native games, Proton and Flatpak Steam. Identify the native components and runtime extensions each requires.
- [ ] Investigate an OpenXR companion, runtime discovery and overlay support with Monado, WiVRn and SteamVR. Keep desktop controls available without game or VR integration.

### Phase 4 — Flatpak distribution

- [ ] Create the KDE runtime manifest, desktop entry integration and AppStream metadata under `hu.pawz.klipper`. Reuse the pinned dependencies and verify codec and driver availability.
- [ ] Test minimal permissions for capture, audio, graphics, shortcuts, autostart and persistent folder access. Verify clip browsing, playback, editing and export as those features land.
- [ ] Test supported overlays, per-application audio and VR across sandbox boundaries. Document limitations and package optional extensions where needed.
- [ ] Automate Flatpak builds and tests in GitHub Actions. Pass the checkout revision into sandboxed builds, publish bundles and matching source, and test installation, updates and removal.
- [ ] Submit the stable package to Flathub for desktop software centers and automatic updates.

## Longer-term ideas

### In-game controls and playback

- Show a brief in-game overlay when recording or instant replay starts or stops, or when a clip is saved.
- Let users watch a clip immediately after saving it to review what just happened.
- Figure out how this could be implemented in an OpenXR overlay for clipping inside of VR

### Clip management and editing

- Build a clip library for browsing and playing saved replays.
- Add a built-in video trimmer and explore optional compression to fit Discord upload limits.
- Support additional output formats, including WebM.

### Audio routing

- Allow individual applications to record to separate audio tracks. For example, a user could put their microphone on track 1, game audio on track 2 and Discord on track 3.

### Platform support

- Evaluate the existing X11 capture fallback and decide what additional support is needed.
- Assess the work required for full Windows support.
- Evaluate equivalent portable packages as support for other platforms matures.
