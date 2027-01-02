# Klipper

Klipper is an open-source instant replay and screen recording app for Linux, written in C++ with Qt 6 and [libobs](https://github.com/obsproject/obs-studio), the recording engine behind OBS Studio. Windows support is planned.

The goal is a “set it and forget it” experience. Start the replay buffer once, then use a shortcut to save the last few moments whenever something worth keeping happens.

## Features

- **Linux native:** Built primarily for Linux
- **Instant replay:** Save the last few moments as a clip without stopping the replay buffer.
- **Screen recording:** Record a full session while keeping instant replay active.
- **Flexible audio:** Choose desktop and microphone devices and record their audio as a mix, on separate tracks, or both.
- **Global shortcuts:** Start or stop recording, save a clip, and toggle the replay buffer on supported Linux desktops.
See the [roadmap](ROADMAP.md) for what works today and what’s planned.

## Downloading

Check [Releases](https://github.com/Kaoplo/klipper/releases) for the latest download for your system. If there’s no suitable release yet, you can try a development build or [build Klipper from source](docs/linux-guide.md).

## Testing the latest unstable build

1. Open [GitHub Actions](https://github.com/Kaoplo/klipper/actions/workflows/build.yml) and select the latest successful run on `main`.
2. Scroll down to **Artifacts** and download `klipper-linux-x86_64.tar.gz`.
3. Extract the archive and run `bin/klipper-gui` from the extracted folder.

The current development build targets Arch Linux and CachyOS on x86-64. It requires OBS Studio, Qt 6 and GLib on your system. See the [Linux guide](docs/linux-guide.md#github-actions-builds) for setup and troubleshooting.

## Building

For setup and troubleshooting, see the [Linux guide](docs/linux-guide.md). You can also [build an experimental x86-64 AppImage](docs/appimage-plan.md#milestone-5--appimage) with OBS, Qt and FFmpeg included.

## Providing feedback

[Open an issue](https://github.com/Kaoplo/klipper/issues/new) to report a bug or request a feature. For bugs, include the steps to reproduce the problem, what you expected and what happened.

Please include your build information. In Klipper, click **About → Copy build information** and paste it into your report.

## Contributing

Klipper is a personal project, and I’m currently not accepting pull requests. Bug reports, feature requests and feedback are welcome.

## License

Copyright © 2026–2027 Kaoplo

Klipper is free software. You can redistribute it and modify it under the [GNU General Public License](LICENSE) as published by the Free Software Foundation, either version 3 or, at your option, any later version (`GPL-3.0-or-later`).

Klipper uses [libobs and plugins](https://github.com/obsproject/obs-studio) developed by the [OBS Project](https://obsproject.com/) and its contributors. See [Third-party notices](THIRD_PARTY_NOTICES.md) for component credits, license terms and upstream sources.
