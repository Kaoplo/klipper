# Klipper roadmap

Klipper 1.0 focuses on making recording and replay settings easier to control, especially while a game is running. The longer-term ideas below are open for exploration and have no target release.

## Version 1.0

### Priority 1 — Address the codebase analysis findings

Implemented the improvement plan from the [codebase analysis](docs/analysis.md). See the [regression tests and desktop checks](README.md#checks) for verification.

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

- [ ] **Video encoding** — Test encoder selection for H.264, HEVC and AV1, including NVIDIA NVENC on supported hardware.

### Planned

#### Portable distribution

- [ ] Evaluate AppImage for Linux and equivalent formats for other platforms. Test OBS helpers, plugins, desktop integration and shortcut registration on a clean system.
- [ ] Options to start with the OS and automatically start instant replay

### Overlay

- [ ] Draw an overlay over the monitor with Wayland
- [ ] Draw on overlay over the monitor with X11
- [ ] Hook into a fullscreen game and draw the overlay over the game

#### Overlay features

- [ ] Toggle recording and instant replay
- [ ] Configure quick settings: Audio, replay length, bitrate, framerate, etc
- [ ] A constant (toggleable) icon in one of the monitor corner that shows recording/instant replay, and mic enabled statuses
- [ ] Clip library, with the ability to quickly view a clip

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
