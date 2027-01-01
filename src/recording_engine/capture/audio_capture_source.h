// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <obs/obs.h>

#include <string>
#include <vector>

namespace klipper {
struct AudioDevice {
    std::string id;
    std::string name;
};
using AudioDevices = std::vector<AudioDevice>;

class AudioCaptureSource {
public:
    static AudioDevices devices(bool microphone);
    static obs_source_t *createDesktopAudio(const std::string &device_id = "default");
    static obs_source_t *createMicrophone(const std::string &device_id = "default");
};

} // namespace klipper
