Klipper @VERSION@ for Linux x86-64 supports instant replay, simultaneous recording, global shortcuts, separate audio tracks and hardware encoding on supported systems.

## Installation

- **AppImage** — Download the AppImage and its matching `.sha256` file. In the download directory, run the commands below. The package includes libobs, Qt and FFmpeg.
- **Arch Linux / CachyOS** — Install `qt6-base`, `glib2`, `obs-studio` and `ffmpeg`. Extract the Linux Arch binary archive and run `klipper-linux-x86_64/bin/klipper-gui`.

```bash
sha256sum --check Klipper-@VERSION@-x86_64.AppImage.sha256
chmod +x Klipper-@VERSION@-x86_64.AppImage
./Klipper-@VERSION@-x86_64.AppImage
```

## Testing and feedback

There are currently no known issues. The AppImage has **not yet been tested on a desktop without OBS installed**. Please report problems with your desktop, GPU, reproduction steps and **About → Copy build information**.

## Sources and checksums

Each package has a matching source archive labeled `appimage-source` or `linux-arch-source`. These include dependency sources and rebuild instructions. Use `SHA256SUMS` to verify the complete set of release assets.
