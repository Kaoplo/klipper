# Native Arch Linux package

The [Build workflow](../../.github/workflows/build.yml) compiles the GUI against Arch packages and stages the application with `obs-ffmpeg-mux` and `obs-nvenc-test`. Users install the [runtime dependencies](../../docs/distribution.md#native-arch-linux) on the host.

[collect.py](collect.py) checks the helpers against the OBS package, verifies the matching Arch build recipe and collects the source inputs. It uses the [shared snapshot](../common/redistribution.py) for Klipper and writes a separate source tarball with provenance records.

[BUILD.md](BUILD.md) is copied into that archive. Its paths assume the extracted source directory.
