# Klipper codebase analysis

> **Archived.** This document records earlier research and design decisions. Use the [current guides](../README.md) for commands, support status and release checks.

**Review snapshot** · Version 0.1.3 · Git commit `37f33d4` · Linux desktop application

**Code quality 5/10 · Structure 7/10**

Klipper has a sound basic design for a small recorder. The Qt interface delegates most work to a background worker, and the engine shares one encoder pair between file recording and replay buffering. Keep that design. The most important changes are to preserve the user's microphone choice, make failed startup recoverable, and ensure the interface reports what OBS has actually captured or saved.

I would address the first two issues before distributing another build. An ordinary settings change can enable microphone capture, and a failed startup can turn into a process termination on exit. Both are more consequential than the visible build and formatting inconsistencies.

## Basis for the ratings

The scores reflect engineering judgment about the current Linux application. A 5 means the main paths are understandable but significant failure cases remain, a 7 means the design is generally easy to extend with some coupling, and a 9 would require consistent behavior backed by automated checks.

| Dimension | Rating | Evidence |
| --- | ---: | --- |
| Code quality | 5/10 | Small functions, explicit defaults, careful filename generation and directory error handling. Partial startup, settings side effects and unconfirmed save messages undermine reliability. |
| Structure | 7/10 | Separate build targets and focused capture, encoding and output components. The settings dialog still reaches into OBS, and no single component owns the state displayed to users. |
| Test coverage and feedback | 2/10 | CI builds and checks the packaged executables. The README supplies a manual smoke test. No automated behavior tests or CTest targets were found. |
| Build and maintenance | 6/10 | Build metadata and helper packaging make bug reports easier to reproduce. Dependency discovery, duplicated configuration and documentation drift make changes harder to verify. |

**Scope and limits.** I reviewed all 25 tracked files under `src/`, the CMake configuration and helper scripts, the [build workflow](../../.github/workflows/build.yml) and the [README](../../README.md). CMake was unavailable on PATH, and libobs was absent from pkg-config and the standard header and library locations. I did not compile or run the application. The findings below trace source paths. Runtime consequences and proposed tests have not been independently reproduced.

## How the application works

| Responsibility | Implementation | Design implication |
| --- | --- | --- |
| Startup and controls | [GUI entry point](../../src/frontend/main.cpp#L11) and [MainWindow](../../src/frontend/main_window.cpp#L29) | The window derives base dimensions from the primary screen, chooses the Videos directory with a home fallback, and queues work to a dedicated Qt thread. [The older demo](../../src/main.cpp) is outside the build. |
| Command handling | [EngineWorker](../../src/frontend/engine_worker.cpp#L17) | Creates output directories, owns the engine and translates results into Qt signals. This is the natural boundary for reporting capabilities and errors. |
| OBS startup | [ObsContext](../../src/recording_engine/core/obs_context.cpp#L76) and [ModuleLoader](../../src/recording_engine/core/module_loader.cpp#L24) | Starts OBS and a GLib loop, configures audio and video, then loads selected system plugins. Plugin availability depends on the host installation. |
| Capture and encoding | [RecordingEngine](../../src/recording_engine/recording_engine.cpp#L45) and [EncoderFactory](../../src/recording_engine/encoding/encoder_factory.cpp#L13) | Tries PipeWire sources and then X11 on Linux. Both outputs receive the same video and audio encoders, so simultaneous use shares encoding work and quality settings. |
| File and replay outputs | [RecordingOutput](../../src/recording_engine/output/recording_output.cpp#L28) and [ReplayBufferOutput](../../src/recording_engine/output/replay_buffer_output.cpp#L19) | Recording generates a fresh [collision-checked path](../../src/recording_engine/recording_engine.cpp#L21) per start. Replay uses a separate directory and [defaults](../../src/recording_engine/config/recording_config.h#L62) of 30 seconds and 500 MB. |

The two outputs are independent once running, but initialization requires both to succeed. A replay setup failure can therefore prevent file recording. Keep shared encoding and consider allowing a working output to remain available when the other fails.

## Findings in priority order

### 1. Saving unrelated settings can enable the microphone — critical

[SettingsPopup](../../src/frontend/settings_window.cpp#L58) unconditionally sets `capture_microphone = true` on its local copy. Save emits that copy even if only FPS changed. Cancel does not emit it. The [engine](../../src/recording_engine/recording_engine.cpp#L101) then requests microphone input using `desktop_audio_device_id`, ignoring the separate microphone ID. Both IDs [default to the same value](../../src/recording_engine/config/recording_config.h#L27), which can conceal the routing error.

A user can unintentionally include conversation in subsequent recordings and clips. Preserve the existing flag unless explicitly changed, use `microphone_device_id`, and show whether the requested input is active.

### 2. Failed startup can leave a joinable thread — critical

[ObsContext::initialize](../../src/recording_engine/core/obs_context.cpp#L76) starts OBS and the GLib thread before resetting video and audio. Either reset can return early. The success flag is set only at the end, and both [shutdown](../../src/recording_engine/core/obs_context.cpp#L122) and the [destructor](../../src/recording_engine/core/obs_context.cpp#L39) skip cleanup when it is false. Destroying a still-joinable `std::thread` terminates the process.

A separate failure later in [engine initialization](../../src/recording_engine/recording_engine.cpp#L52) can leave a screen source attached until shutdown. Track ownership as each resource is acquired. Unwind in reverse order on every failed attempt, including exceptions from [plugin directory traversal](../../src/recording_engine/core/module_loader.cpp#L30). A failed attempt should leave the engine safe to retry immediately.

### 3. Applying settings can interrupt recording and leave stale controls — high

[Saving settings](../../src/frontend/main_window.cpp#L109) blocks the GUI while the worker shuts down, then queues initialization. [Shutdown](../../src/recording_engine/recording_engine.cpp#L113) stops active outputs internally, bypassing the worker signals that update the buttons. [The initialization handler](../../src/frontend/main_window.cpp#L169) leaves old button labels intact and does not disable previously enabled controls on failure. Because [click handlers](../../src/frontend/main_window.cpp#L85) choose commands from button text, a stale label can send the wrong command.

Disable applying changes while either output is active. Have the worker publish engine readiness and separate recording and replay states. Derive controls from that state, disable pending actions and retain the last working configuration until a replacement succeeds.

### 4. The interface can report success prematurely — high

- **Replay.** [The worker](../../src/frontend/engine_worker.cpp#L71) reads the last path immediately after [requesting a save](../../src/recording_engine/output/replay_buffer_output.cpp#L57). See the [current replay behavior](../development.md#checks). An empty path or an older clip can appear as the new result. Show a pending state and report the path only on confirmed completion. Serialize saves until each request has a result.
- **Screen and audio.** [The capture wait defaults to zero](../../src/recording_engine/config/recording_config.h#L49). [Initialization](../../src/recording_engine/recording_engine.cpp#L57) checks source creation without verifying incoming frames, and audio creation failures only reach the console. Distinguish pending permission, usable video and missing audio in the window.
- **Output failures.** [Activity flags](../../src/recording_engine/recording_engine.cpp#L162) change in response to commands. There is no path for unexpected output termination to update those flags. Forward OBS completion and error events through the worker, including the affected output and reason.

### 5. Settings can silently change or ignore selections — medium

[The encoder control](../../src/frontend/settings_window.cpp#L33) sets placeholder text without selecting the configured encoder. Save writes the current text, so a different first item or an empty list can replace the existing ID. The resolution control offers choices that [Save never reads](../../src/frontend/settings_window.cpp#L77). The dialog also queries OBS directly while startup may still be in progress.

Have the worker supply a list of available encoder IDs after initialization. Select the configured ID explicitly, handle unavailable choices visibly and disable the resolution control until it works.

### 6. Ownership and build conventions need tightening — medium

- [RecordingOutput](../../src/recording_engine/output/recording_output.h#L13) and [ReplayBufferOutput](../../src/recording_engine/output/replay_buffer_output.h#L13) own raw handles and release them in destructors. Both are implicitly copyable. The engine currently stores them in unique pointers, but copying a wrapper would create two owners of one reference. Make ownership explicit and prohibit shallow copies.
- [CMake](../../CMakeLists.txt#L62) lists `module_loader.cpp` four times. Qt discovery is quiet despite unconditional linkage. [Encoder enumeration](../../src/recording_engine/encoding/encoder_factory.cpp#L48) uses C++20 designated initializers under a C++17 build, relying on compiler extensions. Consolidate the two nearly identical helper-copy scripts and add a strict C++17 check.
- [CI branch filters](../../.github/workflows/build.yml#L3) are commented out despite the README at the time describing main-only builds. The settings documentation also omits encoder selection. Keep Linux as the declared target while the Windows [identifier typo](../../src/recording_engine/capture/capture_source.cpp#L14) and [missing semicolon](../../src/recording_engine/capture/audio_capture_source.cpp#L22) remain.

## Improvement plan

Each phase can ship as small, independently reviewed changes. Add regression tests alongside each fix, starting with settings and startup. Preserve the current frontend and engine split.

| Order | Work | Completion criteria |
| --- | --- | --- |
| 1. Protect capture choices | Remove the microphone override, fix device routing, preserve encoder selection and disable ineffective settings. Introduce CTest and a settings test using Qt Test. | Save without edits, change only FPS, and cancel. A disabled mic stays disabled. Distinct test device IDs reach the correct sources. A non-first encoder survives reopening. |
| 2. Make startup reversible | Give OBS startup, the GLib loop and owned handles scoped cleanup. Add a small test adapter that can force each initialization step to fail. | Fail video reset, audio reset, source, encoder and output setup in turn. Each case releases acquired resources once, permits repeated shutdown and allows a successful retry in the same process. |
| 3. Synchronize controls | Move encoder discovery and reconfiguration behind the worker. Use typed commands and a single state snapshot. Reject settings changes while busy in both the GUI and worker. | Rapid clicks cannot queue duplicate starts. Both outputs can run together. Stopping either leaves the other active. A failed configuration leaves usable recovery controls. |
| 4. Confirm media results | Handle permission, output and replay events. Disconnect callbacks before teardown and return results to the worker thread. | Delayed or denied permission never shows capture as ready. Two sequential saves identify their own files. A write failure clears pending state and displays an actionable error. |
| 5. Maintain the baseline | Run automated tests in the existing Linux workflow, clean up CMake and align the README. Keep desktop checks separate from headless tests. | CI fails on test or packaging errors. A graphical smoke run verifies playable video and expected audio for recording alone, replay alone and both together, including after reconfiguration and restart. |

**Release check.** Start with the [existing manual checklist](../development.md#checks). Add a microphone-off test after changing bitrate, denial of screen sharing, a failed output write and exit during an active recording. Inspect the resulting files and listen to the audio. These checks cover behavior that a successful build or a status label alone cannot establish.
