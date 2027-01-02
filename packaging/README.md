# Linux packaging

| Target | How it gets OBS | Where to start |
| --- | --- | --- |
| [AppImage](appimage/README.md) | Builds a private libobs and selected plugins | [AppImage build guide](../docs/appimage.md) |
| [Native Arch Linux](native/README.md) | Uses system OBS and ships matching helper programs | [Build workflow](../.github/workflows/build.yml) |

[Common scripts](common/README.md) build the portable dependencies and capture Klipper’s source tree for both formats. Each format has its own rebuild instructions inside the source archive.

See [distribution](../docs/distribution.md) for matching downloads and release checks, and [redistribution](../docs/redistribution.md) for license and source review.
