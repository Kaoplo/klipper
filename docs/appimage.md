# Building a Klipper AppImage

Use this guide to build on Linux x86-64. For an existing download, see [installation](linux-guide.md#installing-an-appimage). For a fast edit and test cycle with system OBS, use the [native development build](development.md).

## Build a distribution bundle

Start at the root of a Git checkout with Docker, BuildKit and network access. Use a clean checkout for release candidates. The source collector includes non-ignored untracked files in project directories. Review them before sharing the archive.

```bash
git status --short
packaging/appimage/build.sh --distribution
```

The [build script](../packaging/appimage/build.sh) builds the [Docker image](../packaging/appimage/Dockerfile) and runs it as your user. The checkout is mounted read-only at `/work`. The writable `/work/build` maps to `build/ubuntu` on the host. Set `JOBS=2` before the command to limit parallel compilation on smaller machines.

A successful run prints the source archive path. Look in `build/ubuntu/appimage/dist/distribution/` for the following set.

| File | Contents |
| --- | --- |
| `Klipper-<version>-x86_64.AppImage` | Application and portable runtime |
| `Klipper-<version>-x86_64.AppImage.sha256` | Checksum for the executable alone |
| `Klipper-<version>-dependencies.txt` | Dependency inventory |
| `Klipper-<version>-corresponding-source.tar.xz` | Sources, build instructions, licenses and rebuild inputs |
| `SHA256SUMS` | Checksums for all four files |

The build runs staging, packaging and verification automatically. Running `package.sh` separately targets the host AppDir and produces only a test image. If a build fails, check the log before using any files left from an earlier run.

## Private dependencies

1. [dependencies.sh](../packaging/common/dependencies.sh) pins source revisions and verifies downloads by SHA-256. [build-ffmpeg.sh](../packaging/common/build-ffmpeg.sh) builds x264 and FFmpeg. [build-obs.sh](../packaging/common/build-obs.sh) builds libobs, its data, graphics backend, helpers and six plugins.
2. [build-klipper.sh](../packaging/common/build-klipper.sh) configures Klipper with `KLIPPER_PORTABLE` enabled. [verify-private.sh](../packaging/common/verify-private.sh) checks the private installation before staging.
3. [stage.sh](../packaging/appimage/stage.sh) assembles `Klipper.AppDir` with Qt, Wayland and X11 support. [AppRun](../packaging/appimage/AppRun) configures the environment for the relocated application.
4. [package.sh](../packaging/appimage/package.sh) creates the executable. Distribution builds use a [source-built Type 2 runtime](../packaging/appimage/runtime/README.md) and the [source collector](../packaging/common/redistribution.py) to match shipped components to their sources.

| OBS modules | Purpose |
| --- | --- |
| `linux-pipewire` and `linux-capture` | Portal-based desktop capture and X11 capture |
| `linux-pulseaudio` | Desktop and microphone audio |
| `obs-x264` | Software H.264 encoding |
| `obs-ffmpeg` | Audio and video encoders, muxing and replay output |
| `obs-nvenc` | NVIDIA hardware encoding on supported systems |

The user can run this build without installing OBS. The host still supplies the desktop portal, PipeWire, a PulseAudio-compatible server and GPU drivers. Qt may use a different style from the native build.

## Local test images

For a test image without source collection, run the builder with its default command.

```bash
docker build -t klipper-builder packaging/appimage
mkdir -p build/ubuntu
docker run --rm --user "$(id -u):$(id -g)" --tmpfs /tmp:exec \
  -v "$PWD:/work:ro" -v "$PWD/build/ubuntu:/work/build" klipper-builder
```

Inspect `build/ubuntu/Klipper.AppDir` or run the image in `build/ubuntu/appimage/dist/`. To rebuild after a Klipper-only edit, append `packaging/appimage/build.sh --reuse-private` after `klipper-builder` in the run command. Rebuild private dependencies after changing the toolchain or source pins.

On a host with Docker, BuildKit and the development packages and tools listed in the [Dockerfile](../packaging/appimage/Dockerfile), you can also run `packaging/appimage/build.sh` directly. Use a checkout path without spaces. This places the AppDir and `appimage/dist/` directly under `build/`. Use `packaging/appimage/build.sh --reuse-private` for subsequent application edits.

## Verification and troubleshooting

To recheck a trusted distribution build from the repository root, run

```bash
(cd build/ubuntu/appimage/dist/distribution && sha256sum --check SHA256SUMS)
packaging/appimage/verify-distribution.sh build/ubuntu/appimage/dist/distribution
```

The verifier executes the image. Use the checksum step alone for an untrusted download. For an interactive check, follow [testing a local AppImage](linux-guide.md#testing-a-local-appimage).

- **Missing source archive** — Check that the command included `--distribution` and completed successfully. In CI, download the [separate source artifact](distribution.md#github-actions-builds).
- **Missing Ubuntu source revision** — Refresh the builder and rebuild against current indexes, or restore the matching signed indexes. See [redistribution](redistribution.md) for provenance checks.
- **Unexpected host libraries** — Check the private build log, then test the staged AppDir through `AppRun`. The bare GUI in the compiler output lacks the portable directory layout.

Before publishing, complete the [release checks](distribution.md#release-checks) on real desktops.
