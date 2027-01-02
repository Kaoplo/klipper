# Dependency builds and source collection

[build-private.sh](build-private.sh) coordinates the portable build. [dependencies.sh](dependencies.sh) verifies pinned downloads, then the [FFmpeg](build-ffmpeg.sh), [OBS](build-obs.sh) and [Klipper](build-klipper.sh) scripts build against a private prefix. [verify-private.sh](verify-private.sh) checks the result before AppImage staging.

Both packaging jobs use the `snapshot` command in [redistribution.py](redistribution.py) to copy Klipper sources, assets, build files and documentation. The AppImage job also uses it to inventory staged binaries, collect licenses and assemble the distribution files. [ubuntu-sources.sh](ubuntu-sources.sh) retrieves the corresponding Ubuntu sources using exact package versions.

[BUILD.md](BUILD.md) travels inside the AppImage source archive. Update it when rebuild steps change. Review the [Ubuntu license table](licenses/README.md) whenever the library set changes.
