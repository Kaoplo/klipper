// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "recording_engine/capture/audio_capture_source.h"

namespace klipper {

namespace {
#if defined(_WIN32)
constexpr auto desktopId = "wasapi_output_capture";
constexpr auto microphoneId = "wasapi_input_capture";
#else
constexpr auto desktopId = "pulse_output_capture";
constexpr auto microphoneId = "pulse_input_capture";
#endif

obs_source_t *createAudioSource(const char *source_id, const char *name, const std::string &device_id) {
    obs_data_t *settings = obs_data_create();
    obs_data_set_string(settings, "device_id", device_id.c_str());
    obs_source_t *source = obs_source_create(source_id, name, settings, nullptr);
    obs_data_release(settings);
    if (source && !(obs_source_get_output_flags(source) & OBS_SOURCE_AUDIO)) {
        obs_source_release(source);
        return nullptr;
    }
    return source;
}
} // namespace

AudioDevices AudioCaptureSource::devices(bool microphone) {
    AudioDevices devices;
    auto *properties = obs_get_source_properties(microphone ? microphoneId : desktopId);
    if (!properties)
        return devices;

    if (auto *list = obs_properties_get(properties, "device_id")) {
        for (size_t i = 0; i < obs_property_list_item_count(list); ++i) {
            const char *id = obs_property_list_item_string(list, i);
            const char *name = obs_property_list_item_name(list, i);
            if (id && *id && name && std::string(id) != "default")
                devices.push_back({id, name});
        }
    }
    obs_properties_destroy(properties);
    return devices;
}

obs_source_t *AudioCaptureSource::createDesktopAudio(const std::string &device_id) {
    return createAudioSource(desktopId, "DesktopAudio", device_id);
}

obs_source_t *AudioCaptureSource::createMicrophone(const std::string &device_id) {
    return createAudioSource(microphoneId, "Microphone", device_id);
}
} // namespace klipper
