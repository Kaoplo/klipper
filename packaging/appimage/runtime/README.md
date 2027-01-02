# AppImage runtime

The runtime is the executable prefix that mounts or extracts the AppImage before launching `AppRun`. The [Dockerfile](../Dockerfile) builds it in an isolated Alpine stage, then copies the results into the Ubuntu builder.

[runtime.tsv](runtime.tsv) lists each source archive, URL, checksum and license. Docker uses [local archives](sources/README.md) when present. [libraries.sh](libraries.sh) compiles the dependencies and [build.sh](build.sh) links the runtime with networking disabled. Keep the link map, package inventory and recipe hashes with the resulting binary.

The builder logs each download and retries network errors. If the primary download fails, musl and zlib also have fallback mirrors at Buildroot and Alpine respectively. All inputs use the same pinned SHA-256 regardless of origin. A checksum mismatch stops the build immediately. Check the reported filename, origin and digest before changing a pin.

To diagnose just the download stage from the repository root, run

```bash
docker build --progress=plain --target runtime-tools packaging/appimage
```

[verify.py](verify.py) checks the runtime in the packaged image. After a pin or recipe change, rebuild the Docker image and follow the [relinking instructions](../../../docs/redistribution.md).
