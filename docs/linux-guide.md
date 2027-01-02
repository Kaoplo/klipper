# Using Klipper on Linux

The [AppImage](#installing-an-appimage) includes OBS, Qt and FFmpeg. For the Arch Linux package, use the [native download instructions](distribution.md#native-arch-linux). For a source checkout, use the [development guide](development.md).

## Installing an AppImage

From a GitHub Release, download the AppImage and its matching `.sha256` file into the same directory. For a development build, download the `klipper-appimage-x86_64-<run>.<attempt>` artifact from a successful [Build workflow](../.github/workflows/build.yml) run. Extract the ZIP into its own directory. The source download is optional for installation. Run the following in that directory, substituting the version on your download.

```bash
sha256sum --check Klipper-0.3.0-alpha.1-x86_64.AppImage.sha256
install -Dm755 Klipper-0.3.0-alpha.1-x86_64.AppImage "$HOME/Applications/Klipper.AppImage"
"$HOME/Applications/Klipper.AppImage"
```

Stop if a checksum fails. The install step restores the executable bit and gives the launcher a stable path. In **Settings → Shortcuts**, choose **Install Desktop Entry** if offered. Approve the shortcut and screen selection prompts.

- **Update** by quitting Klipper, checking the new download and repeating the install command at the same path. Keep the previous image until you have checked recording and replay.
- **Repair** a moved launcher by opening the new file directly and choosing **Update Desktop Entry**. Klipper preserves custom launchers. See [global shortcuts](#global-shortcuts) for native installs.
- **Remove** by quitting Klipper and deleting the image. Under `${XDG_DATA_HOME:-$HOME/.local/share}`, inspect `applications/hu.pawz.klipper.desktop`. Remove it only if its Exec line points to that image. Remove `icons/hicolor/512x512/apps/hu.pawz.klipper.png` only if no other installation uses it. Leave settings and recordings in place.

The x86-64 package includes OBS, FFmpeg and Qt. Graphics drivers and capture services come from the desktop. On Wayland, check PipeWire, the desktop portal and its desktop-specific backend. Audio capture requires a PulseAudio-compatible server. Hardware encoder availability depends on the GPU and driver. If FUSE mounting fails, check access to `/dev/fuse` and the presence of `fusermount3` or `fusermount`, or use the [extraction command](#testing-a-local-appimage) with the path to your image.

## Testing a local AppImage

Follow the [AppImage build instructions](appimage.md#local-test-images) to create the image and its SHA-256 file. From the repository root, run the following commands. For a Docker build, use `build/ubuntu/appimage/dist` in the first command. Substitute the version in your build if it differs.

```bash
cd build/appimage/dist
sha256sum --check Klipper-0.3.0-alpha.1-x86_64.AppImage.sha256
chmod +x Klipper-0.3.0-alpha.1-x86_64.AppImage
./Klipper-0.3.0-alpha.1-x86_64.AppImage
```

For temporary extraction without FUSE, run this from the same directory.

```bash
./Klipper-0.3.0-alpha.1-x86_64.AppImage --appimage-extract-and-run
```

For startup diagnostics, add `--check-runtime` to validate bundled files or `--check-obs` to initialize OBS and check capture sources, encoders and outputs. Both commands exit before recording. See [global shortcuts](#global-shortcuts) for launcher installation and relocation.

## Run

Start Klipper from its launcher or executable in your graphical session. Run it from a terminal to see OBS logs. Klipper uses your desktop theme icon when available and includes a fallback icon.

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
cmake --install build/dev --prefix "$HOME/.local"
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
| Plugin directory missing, encoder creation fails, or no capture source is available | Check configured plugin paths and the registered source/encoder types printed at startup. Keep libobs and its plugins from a compatible installation. |
| OBS cannot open a display or reset video | Run within a graphical desktop session with working graphics drivers. A headless shell is insufficient for normal operation. |
| Blank capture or no portal prompt | Check PipeWire and your desktop portal backend, then approve screen sharing before starting recording. |
| No desktop audio | Check the default output device and PulseAudio-compatible audio service. Audio-source creation failures are logged but do not necessarily abort initialization. |
| Recording or replay output fails | Check directory permissions, available storage, the `obs-ffmpeg` plugin, and mux-helper availability. |

If a build fails before it starts, see [development troubleshooting](development.md#troubleshooting). For a bug report, include **About → Copy build information** and the relevant terminal output. Remove screen restore tokens and private paths before sharing logs.
