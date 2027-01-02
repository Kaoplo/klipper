# Native Arch Linux package

The [Build workflow](../../.github/workflows/build.yml) compiles the GUI against Arch packages and stages the application with `obs-ffmpeg-mux` and `obs-nvenc-test`. Users install the [runtime dependencies](../../docs/distribution.md#native-arch-linux) on the host.

[collect.py](collect.py) checks the helpers against the OBS package, verifies the matching Arch build recipe and collects the source inputs. It uses the [shared snapshot](../common/redistribution.py) for Klipper and writes a separate source tarball with provenance records.

For each Arch recipe, the collector makes up to three shallow Git clone attempts in clean directories. If Git transport keeps failing, it requests the same tag through Arch GitLab’s archive API. It records the source URL and commit in `PROVENANCE.txt` and applies the same package name, version and source checks. The OBS `PKGBUILD` must match the SHA-256 in the installed package’s `.BUILDINFO`.

Both endpoints depend on Arch GitLab. If both are unavailable, retry the failed job after service recovers. A version or checksum mismatch requires review before distribution.

[BUILD.md](BUILD.md) is copied into that archive. Its paths assume the extracted source directory.
