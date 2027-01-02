# Rebuilding the Klipper AppImage

Run these commands from the extracted archive root on Linux x86-64 with Docker.

```bash
sha256sum --check SHA256SUMS
cd klipper
cp ../runtime/*.tar.* packaging/appimage/runtime/sources/
docker build -t klipper-builder packaging/appimage
docker run --rm --user "$(id -u):$(id -g)" -v "$PWD:/work" klipper-builder packaging/appimage/build.sh
```

The build reads the five pinned archives from `klipper/build/private/downloads`. The OBS recipe rewrites the module list. Compare it with `obs-plugins.cmake` in the downloads directory. The scripts under `packaging/common` record the configure flags. See `../obs-options.txt`, `../build-packages.txt` and `../licenses/DEPENDENCIES.txt` for the original environment.

The builder downloads Ubuntu and Alpine build tools. With an existing builder, prefill `build/appimage/tools` with the verified linuxdeploy.AppImage and appimagetool-1.9.1 from the URLs in build.sh and package.sh to run with Docker's `--network none`. Rebuilding produces a local AppImage in `build/appimage/dist`. Git metadata, timestamps and updated Ubuntu packages can change the bytes.

For each bundled Ubuntu library, `../ubuntu/<source>/` contains the descriptor, upstream source and packaging changes. Use `dpkg-source -x path/to/package.dsc` in a fresh directory, then install the package build dependencies and run `dpkg-buildpackage -b -uc -us` in the unpacked tree to rebuild it. To replace a shared library, run the image with `--appimage-extract`, replace the library in `squashfs-root/usr/lib` with a compatible build and run `squashfs-root/AppRun`.

To rebuild the outer runtime alone, run the following from the extracted `klipper` directory after copying the seven archives as above.

```bash
docker build --target runtime --output type=local,dest=build/runtime packaging/appimage
(cd build/runtime && sha256sum --check SHA256SUMS)
sha256sum build/runtime/runtime-x86_64
```

Compare the digest with the runtime entry in `../runtime/SHA256SUMS`. Inspect `../runtime/link.map` and `../runtime/alpine-packages.txt` for the original linked objects and tools. To relink with a modified library, replace its archive, update its SHA-256 in `packaging/appimage/runtime/runtime.tsv`, then repeat the builder and application build commands. The library recipe applies the upstream FUSE patch from runtime.tar.gz. Keep local changes compatible with that patch.
