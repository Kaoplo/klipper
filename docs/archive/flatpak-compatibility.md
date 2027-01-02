# Flatpak compatibility with planned Klipper features

> **Archived.** This document records earlier research and design decisions. Use the [current guides](../README.md) for commands, support status and release checks.

**Design assessment** · These risks come from the [roadmap](../../ROADMAP.md), Klipper's current implementation and upstream interfaces. They are estimates pending desktop and hardware tests. See [Linux packaging](linux-packaging.md) for the proposed build and release process.

The most important question is **where each feature runs**. A recording indicator can be a desktop window. A menu that controls a fullscreen game needs reliable focus handling. A graphics layer rendered by the game must be available inside the game's environment. Packaging Klipper as an AppImage simplifies native integration, but it does not change the compositor's capabilities or grant access to a sandboxed game.

## Relative implementation risk

These ratings include both platform limitations and packaging work. They describe the difficulty of delivering the feature reliably across desktops.

| Feature | Flatpak | AppImage | Main uncertainty |
| --- | --- | --- | --- |
| Screen recording and instant replay | Low | Low | Working portals, audio service and matched OBS components |
| Global shortcuts | Medium | Medium | Desktop backend, user approval and conflicts |
| Start at login | Medium | Low | Background and autostart permission |
| Start replay automatically | Medium | Medium | Restoring the capture session |
| Persistent indicator and Wayland overlay | Medium | Medium | Compositor protocol support and capture visibility |
| X11 overlay | Medium | Low | X11 access and window stacking |
| Interactive fullscreen menu | High | Medium | Pointer lock, focus transfer and desktop-specific integration |
| Rendering inside a game | Very high | High | Getting a compatible graphics component into each game runtime |
| VR overlay | Very high | High | Runtime discovery, libraries, sockets and overlay extension support |
| Per-application audio | High | Medium | Seeing and connecting audio streams under session policy |
| Clip library, playback, trimming, compression and WebM | Low | Low | Folder grants, codecs and temporary files |
| Hardware encoding | Medium | Medium | Host drivers, compatible libraries and GPU selection |

## Desktop overlays and controls

### Status indicator

Start with a transparent, click-through Qt window that shows recording time, replay state and microphone status. It should leave keyboard focus with the game. Allow users to turn it off and choose the output, including a monitor other than the one being recorded.

On Wayland, prototype [LayerShellQt](https://github.com/KDE/layer-shell-qt) for corner anchoring, layer selection and keyboard interactivity. The [layer-shell protocol and compositor matrix](https://wayland.app/protocols/wlr-layer-shell-unstable-v1) lists support in KWin, Hyprland and Sway. GNOME's Mutter lacks this protocol in the reviewed matrix. Detect support at runtime and provide notifications or a normal control window when unavailable. A GNOME Shell extension would be a separate component to maintain.

On X11, test a transparent Qt window with the window manager's [stacking rules](https://specifications.freedesktop.org/wm/latest-single/). An always-on-top request may still leave a window under a focused fullscreen game. In Flatpak, `--socket=fallback-x11` exposes X11 only when Wayland is unavailable. Test both X11 and native Wayland sessions before relying on that permission.

### Interactive fullscreen menu

Use the [GlobalShortcuts portal](https://flatpak.github.io/xdg-desktop-portal/docs/doc-org.freedesktop.portal.GlobalShortcuts.html) to open the menu. Klipper already [registers actions](../../src/frontend/shortcuts/global_shortcuts.cpp) this way. Preserve its visible registration errors and focused-window fallback. A local shortcut cannot open a hidden menu while another application has focus.

Test opening and dismissing the menu while a game has grabbed the pointer. Verify keyboard navigation, mouse input, focus return, mixed display scales, fullscreen and borderless modes, and Gamescope. Keep the passive indicator separate from the focus-taking menu. Show a short confirmation after a clip is actually saved.

The planned audio, bitrate, frame-rate and replay-length controls have a separate engine constraint. [EngineWorker](../../src/frontend/engine_worker.cpp) currently rejects settings changes while outputs are busy. Identify which controls can change live, and clearly mark changes that require stopping or restarting an output. Opening the menu should never silently discard the replay buffer.

[GPU Screen Recorder](https://flathub.org/en/apps/com.dec05eba.gpu_screen_recorder) demonstrates a fullscreen UI distributed through Flatpak. Its [manifest](https://github.com/flathub/com.dec05eba.gpu_screen_recorder/blob/master/com.dec05eba.gpu_screen_recorder.yml) includes input devices, host files, PipeWire, X11, Wayland and several desktop D-Bus services. Its listing describes host files that can survive removal. Those permissions cover the whole application. Evaluate each Klipper feature individually before broadening access.

### Keeping overlays out of recordings

Decide whether the indicator, menu and clip preview should appear in saved footage. The [ScreenCast portal](https://flatpak.github.io/xdg-desktop-portal/docs/doc-org.freedesktop.portal.ScreenCast.html) offers monitor and window sources, with no general request to exclude a specific overlay from monitor capture. A compositor may include everything visible on that monitor.

Record a short clip with the indicator visible, open the menu and play a clip. Inspect both video and audio for unintended content. Compare monitor capture with game-window capture. If needed, offer another display, a hidden indicator or compositor-specific exclusion where supported. Direct game capture could take frames before drawing the overlay, but that depends on the rendering order. Test each path before promising clean footage.

## Drawing inside games

A Vulkan layer or OpenGL integration must be discoverable by the game. The [Flatpak sandbox](https://docs.flatpak.org/en/latest/sandbox-permissions.html) isolates host processes and files, and separate Flatpak applications have distinct installations. A library placed under Klipper's `/app/lib` is private to Klipper.

| Where the game runs | Candidate integration for either Klipper package |
| --- | --- |
| Native Steam, Lutris or a standalone game | A native component compatible with the game's launcher, graphics API and runtime. A Flatpak recorder would need a way to communicate with that component outside its sandbox. |
| Flatpak Steam, Heroic or another Flatpak launcher | A compatible extension in the launcher's runtime, such as a Vulkan layer. Match the launcher's base runtime branch and required architectures. Verify that the game actually loads it. |

[MangoHud](https://github.com/flightlessmango/MangoHud#flatpak) ships a separate Vulkan layer for Flatpak. [OBS Vulkan game capture](https://github.com/nowrep/obs-vkcapture#about-flatpak) distinguishes the recorder plugin from the game-side capture tools. Both illustrate why the game's packaging matters even when Klipper itself is native.

Prototype one native game and one Flatpak Steam game before choosing a distribution model. Test Proton and the graphics APIs the project intends to support. Budget for up to three deliverables, the recorder, a native integration and a [Flatpak runtime extension](https://docs.flatpak.org/en/latest/extension.html). Keep game integration opt-in. Use the desktop overlay or shortcuts for unsupported games, including those whose anti-cheat policies restrict third-party components.

## Login, background operation and automatic replay

A native build can offer a user-level XDG autostart entry. A Flatpak should use [RequestBackground](https://flatpak.github.io/xdg-desktop-portal/docs/doc-org.freedesktop.portal.Background.html) and handle the separate results for background operation and login startup. Neither grants screen capture.

1. At desktop login, load the user's startup and screen-selection preferences. Allow portal and audio services time to become available.
2. If the user opted into automatic replay, try to restore the previous selection. Preserve the existing [single-use token handling](../../src/frontend/engine_worker.cpp) and keep tokens out of diagnostics.
3. Wait for a live capture source, verify the output directory and start the buffer. Show the running indicator only when startup succeeds.
4. If permission is denied, a display disappears or the token expires, show the inactive state and offer screen selection or retry. A background process alone gives no assurance that the last 30 seconds are available.

Test login after reboot, monitor changes, denied background access, revoked screen permission and repeated restarts. Confirm that shortcuts work with another window focused. When using Flatpak, rely on its exported app identity and avoid offering the native launcher installer inside the sandbox.

## Per-application audio

Klipper's [PulseAudio sources](../../src/recording_engine/capture/audio_capture_source.cpp) select devices. The [mixer mapping](../../src/recording_engine/audio/audio_routing.h) assumes a desktop source and a microphone. A microphone, game and Discord on independent tracks require a way to select application streams and a more general mapping from sources to OBS mixers. Retain the current device-based presets.

The PipeWire connection authorized by the ScreenCast portal provides selected screen streams. Discovering application audio may require a separate connection to the audio graph. Evaluate [OBS PipeWire Audio Capture](https://github.com/dimtpap/obs-pipewire-audio-capture) and check its license and compatibility with the pinned OBS build. If adopted, package the module and its data for Klipper and update the module allowlist. Installing a plugin for the OBS Studio Flatpak does not install it for Klipper.

Test whether the Flatpak needs `--filesystem=xdg-run/pipewire-0`. Access to that socket is broader than portal screen capture, and [PipeWire](https://docs.pipewire.org/devel/page_module_access.html) and [WirePlumber](https://pipewire.pages.freedesktop.org/wireplumber/policies/client_access.html) can still apply client permissions.

Record a native game, a Proton game and a sandboxed chat application. Restart the applications and check that routing reconnects correctly. Listen to each track in both a recording and a replay. Check for duplicate desktop audio, microphone leakage, preview feedback and changes to normal playback. Report unavailable sources explicitly.

## VR overlays

Investigate an optional companion that controls the existing recorder from a headset. Check for [`XR_EXTX_overlay`](https://registry.khronos.org/OpenXR/specs/1.0/man/html/XrSessionCreateInfoOverlayEXTX.html) on the active OpenXR runtime before relying on it. Evaluate Monado, WiVRn and SteamVR separately, including whether OpenVR support is needed. [WayVR](https://github.com/wayvr-org/wayvr) is a useful implementation reference.

Flatpak adds runtime discovery and communication work. The OpenXR configuration can point at a shared library outside the sandbox, and the runtime server may use a socket the client cannot see. The [WiVRn Steam Flatpak instructions](https://github.com/WiVRn/WiVRn#steam-flatpak) illustrate how installation method affects the required paths. Test native and sandboxed combinations with a headset. Keep the ordinary recorder usable without a VR runtime.

## Clip management and storage

[Output settings](../../src/frontend/settings/output_settings.cpp) accept typed paths and directory selections. The default `Videos/Klipper` and `Replays` subdirectory fit the Flatpak Videos permission. Typing an absolute path such as `/mnt/games/Recordings` does not grant access to it.

Use the [FileChooser portal](https://flatpak.github.io/xdg-desktop-portal/docs/doc-org.freedesktop.portal.FileChooser.html) and [Documents portal](https://flatpak.github.io/xdg-desktop-portal/docs/doc-org.freedesktop.portal.Documents.html) for additional folders. Persist the returned location and verify read, write and replacement operations after restart. Offer reselection when a grant is withdrawn or a drive is disconnected.

Test library indexing, thumbnails, playback, rename and deletion on a secondary SSD, removable disk and network mount. [Video-only output](../../src/recording_engine/output/video_only.cpp) already creates a temporary directory beside the recording and replaces the file. Exercise that path alongside trimming, compression for upload limits and WebM export. Verify that the packaged codecs support each format, that temporary space is available and that a failed export preserves the original.

## GPU support and diagnostics

Flatpak uses [graphics driver extensions](https://docs.flatpak.org/en/latest/extension.html). Check driver updates, NVENC library availability, VA-API codec support and GPU selection on hybrid systems. An AppImage still has to work with host drivers. Test real encoding with each supported codec rather than inferring capabilities from the host's FFmpeg installation.

Extend the existing About and build information with package format, runtime branch, OBS version, display backend, capture source, GPU, working encoders, shortcut status and overlay backend. Exclude restore tokens and private filenames. Use this information to distinguish a missing module from a denied permission or an unavailable driver.

## Shared controls

Keep [RecordingEngine](../../src/recording_engine/recording_engine.cpp) and its worker in charge of one capture session. Start with an in-process interface for the Qt window and desktop overlay. Expose commands to start and stop recording or replay, save a clip and control the microphone. Publish confirmed state, pending operations, errors and clip-save results to all views.

If a game or VR component needs a separate process, add a small, versioned local D-Bus or Unix socket interface. Restrict access to intended clients, expose only the required commands and test reconnects and permission denial across sandbox boundaries. Keep encoding and OBS dependencies in the recorder. A companion disconnect should leave an active recording intact.
