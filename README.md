# Klipper

Klipper is an open-source instant replay and screen recording app for Linux, written in C++ with Qt 6 and [libobs](https://github.com/obsproject/obs-studio), the recording engine behind OBS Studio. Windows support is planned.

The goal is a “set it and forget it” experience. Start the replay buffer once, then use a shortcut to save the last few moments whenever something worth keeping happens.

## Features

- **Instant replay** — Save the last few moments as a clip without stopping the replay buffer.
- **Screen recording** — Record a full session while keeping instant replay active.
- **Flexible audio** — Choose desktop and microphone devices and record their audio as a mix, on separate tracks, or both.
- **Global shortcuts** — Start or stop recording, save a clip, and toggle the replay buffer on supported Linux desktops.

See the [roadmap](ROADMAP.md) for what works today and what’s planned.

## Downloading

Check [Releases](https://github.com/Kaoplo/klipper/releases) for the latest download for your system. If there’s no suitable release yet, you can try a development build or [build Klipper from source](docs/development.md).

## Testing the latest unstable build

In **Actions → Build**, open the latest successful run on `main`. Choose an artifact for your system.

- **Linux x86-64 AppImage** — Download the `klipper-appimage-x86_64-…` artifact, extract the ZIP and follow the [installation guide](docs/linux-guide.md#installing-an-appimage). OBS is bundled.
- **Native Arch Linux or CachyOS** — Download `klipper-linux-x86_64.tar.gz`, extract it and run `bin/klipper-gui`. Install the [native dependencies](docs/distribution.md#native-arch-linux) first.

## Documentation

- [Install Klipper, configure shortcuts and troubleshoot recording](docs/linux-guide.md)
- [Build from source and run the tests](docs/development.md)
- [Explore the application components](src/README.md)
- [Package an AppImage](docs/appimage.md)
- [Verify downloads and prepare a release](docs/distribution.md)

See the [documentation index](docs/README.md) for source and license reviews and archived plans.

## Providing feedback

[Open an issue](https://github.com/Kaoplo/klipper/issues/new) to report a bug or request a feature. For bugs, include the steps to reproduce the problem, what you expected and what happened.

Please include your build information. In Klipper, click **About → Copy build information** and paste it into your report.

## Contributing

Klipper is a personal project, and I’m currently not accepting pull requests. Bug reports, feature requests and feedback are welcome.

## License

Copyright © 2026–2027 Kaoplo

Klipper is free software. You can redistribute it and modify it under the [GNU General Public License](LICENSE) as published by the Free Software Foundation, either version 3 or, at your option, any later version (`GPL-3.0-or-later`).

Klipper uses [libobs and plugins](https://github.com/obsproject/obs-studio) developed by the [OBS Project](https://obsproject.com/) and its contributors. See [Third-party notices](THIRD_PARTY_NOTICES.md) for component credits, license terms and upstream sources.
