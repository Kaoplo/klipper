// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "recording_engine/capture/capture_source.h"

#include <vector>

namespace klipper {

bool CaptureSource::isPipeWire(const std::string &id) {
    return id == "pipewire-screen-capture-source" || id == "pipewire-desktop-capture-source";
}

std::string CaptureSource::restoreToken(obs_source_t *source) {
    auto *settings = obs_source_get_settings(source);
    if (!settings)
        return {};
    std::string token = obs_data_get_string(settings, "RestoreToken");
    obs_data_release(settings);
    return token;
}

obs_source_t *CaptureSource::createScreenCapture(const std::string &preferred_id, const std::string &token) {
#if defined(_WIN32)
    std::vector<std::string> candidates = {
        preferred_id,
        "monitor_capture", // desktop duplication api
    };
#else
    std::vector<std::string> candidates = {
        preferred_id,
        "pipewire-desktop-capture-source", // pipewire source
        "xshm_input",                      // fallback to x11
    };
#endif
    for (auto &id : candidates) {
        obs_data_t *settings = nullptr;
        if (isPipeWire(id) && !token.empty()) {
            settings = obs_data_create();
            obs_data_set_string(settings, "RestoreToken", token.c_str());
        }
        obs_source_t *source = obs_source_create(id.c_str(), "ScreenCapture", settings, nullptr);
        if (settings)
            obs_data_release(settings);
        if (!source)
            continue;
        // libobs can return a placeholder for an unregistered source.
        if (obs_source_get_output_flags(source) & OBS_SOURCE_VIDEO)
            return source;
        obs_source_release(source);
    }
    return nullptr;
}
} // namespace klipper