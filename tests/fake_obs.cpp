// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

// The Linux test executable substitutes the device-facing libobs entry points.
// Data, signal and procedure handlers use the real shared library.
#include "fake_obs.h"
#include <obs/obs.h>
#include <obs/util/bmem.h>
#include <obs/util/platform.h>
#include <cstring>

struct obs_source {
    std::string id;
};
struct obs_encoder {};
struct obs_output {
    signal_handler_t *events;
    proc_handler_t *procedures;
};

namespace fake {
static obs_output_t *file, *buffer;
static std::string lastPath;

void stopped(bool replay, int code) {
    calldata_t data{};
    calldata_set_int(&data, "code", code);
    signal_handler_signal((replay ? buffer : file)->events, "stop", &data);
    calldata_free(&data);
}

void saved(const std::string &path) {
    lastPath = path;
    calldata_t data{};
    signal_handler_signal(buffer->events, "saved", &data);
    calldata_free(&data);
}
} // namespace fake

using namespace fake;
bool obs_startup(const char *, const char *, profiler_name_store_t *) {
    ++live;
    return true;
}
void obs_shutdown() {
    --live;
}
int obs_reset_video(obs_video_info *) {
    return failure == Failure::Video ? OBS_VIDEO_FAIL : OBS_VIDEO_SUCCESS;
}
bool obs_reset_audio(const obs_audio_info *) {
    return failure != Failure::Audio;
}
void obs_post_load_modules() {
}
bool obs_enum_input_types(size_t, const char **) {
    return false;
}
bool obs_enum_encoder_types(size_t index, const char **id) {
    if (index >= registered.size())
        return false;
    *id = registered[index].c_str();
    return true;
}
obs_encoder_type obs_get_encoder_type(const char *) {
    return OBS_ENCODER_VIDEO;
}
uint32_t obs_get_encoder_caps(const char *id) {
    if (std::strcmp(id, "av1_ffmpeg_vaapi") == 0)
        return OBS_ENCODER_CAP_INTERNAL;
    if (std::strcmp(id, "ffmpeg_hevc_nvenc") == 0)
        return OBS_ENCODER_CAP_DEPRECATED;
    return 0;
}
bool obs_output_initialize_encoders(obs_output_t *, uint32_t flags) {
    return flags == OBS_OUTPUT_VIDEO && (!rejectHardware || attempted.back() == "obs_x264");
}
video_t *obs_get_video() {
    return nullptr;
}
audio_t *obs_get_audio() {
    return nullptr;
}

obs_source_t *obs_source_create(const char *id, const char *name, obs_data_t *settings, obs_data_t *) {
    if (failure == Failure::Screen)
        return nullptr;
    if (std::strcmp(name, "ScreenCapture") == 0) {
        if (!pipeWireAvailable && std::strncmp(id, "pipewire-", 9) == 0)
            return nullptr;
        ++screenRequests;
        suppliedToken = settings ? obs_data_get_string(settings, "RestoreToken") : "";
        portalToken = suppliedToken;
    } else if (settings) {
        (std::strcmp(name, "Microphone") == 0 ? microphone : desktop) =
            obs_data_get_string(settings, "device_id");
    }
    ++live;
    return new obs_source{id};
}
const char *obs_source_get_id(const obs_source_t *source) {
    return source->id.c_str();
}
obs_data_t *obs_source_get_settings(const obs_source_t *) {
    auto *settings = obs_data_create();
    obs_data_set_string(settings, "RestoreToken", portalToken.c_str());
    return settings;
}
void obs_source_release(obs_source_t *source) {
    --live;
    delete source;
}
obs_properties_t *obs_get_source_properties(const char *id) {
    auto *properties = obs_properties_create();
    auto *list = obs_properties_add_list(properties, "device_id", "Device", OBS_COMBO_TYPE_LIST,
                                         OBS_COMBO_FORMAT_STRING);
    obs_property_list_add_string(list, "Default", "default");
    if (std::strcmp(id, "pulse_input_capture") == 0)
        obs_property_list_add_string(list, "USB Microphone", "usb");
    else
        obs_property_list_add_string(list, "Headphones", "speaker");
    return properties;
}
void obs_source_set_audio_mixers(obs_source_t *, uint32_t mask) {
    mixerMasks.push_back(mask);
}
void obs_set_output_source(uint32_t, obs_source_t *) {
}
uint32_t obs_source_get_output_flags(const obs_source_t *) {
    return OBS_SOURCE_AUDIO | OBS_SOURCE_VIDEO;
}
bool obs_source_active(const obs_source_t *) {
    return true;
}
uint32_t obs_source_get_width(obs_source_t *) {
    return ready ? 1920 : 0;
}
uint32_t obs_source_get_height(obs_source_t *) {
    return ready ? 1080 : 0;
}

obs_encoder_t *obs_video_encoder_create(const char *id, const char *, obs_data_t *, obs_data_t *) {
    attempted.emplace_back(id);
    if (failure == Failure::Encoder || std::strcmp(id, "invalid") == 0)
        return nullptr;
    ++live;
    return new obs_encoder;
}
obs_encoder_t *obs_audio_encoder_create(const char *, const char *, obs_data_t *, size_t mixer,
                                        obs_data_t *) {
    mixers.push_back(mixer);
    ++live;
    return new obs_encoder;
}
void obs_encoder_release(obs_encoder_t *encoder) {
    --live;
    delete encoder;
}
void obs_encoder_update(obs_encoder_t *, obs_data_t *) {
}
void obs_encoder_set_video(obs_encoder_t *, video_t *) {
}
void obs_encoder_set_audio(obs_encoder_t *, audio_t *) {
}

obs_output_t *obs_output_create(const char *id, const char *, obs_data_t *, obs_data_t *) {
    const bool replay = std::strcmp(id, "replay_buffer") == 0;
    if (failure == (replay ? Failure::Replay : Failure::File))
        return nullptr;
    auto *output = new obs_output{signal_handler_create(), proc_handler_create()};
    ++live;
    (replay ? buffer : file) = output;
    signal_handler_add(output->events, "void stop(int code)");
    signal_handler_add(output->events, "void saved()");
    proc_handler_add(output->procedures, "void save()", [](void *, calldata_t *) { ++saves; }, nullptr);
    proc_handler_add(
        output->procedures, "void get_last_replay(out string path)",
        [](void *, calldata_t *data) { calldata_set_string(data, "path", lastPath.c_str()); }, nullptr);
    return output;
}
void obs_output_release(obs_output_t *output) {
    --live;
    signal_handler_destroy(output->events);
    proc_handler_destroy(output->procedures);
    delete output;
}
void obs_output_update(obs_output_t *, obs_data_t *) {
}
void obs_output_set_video_encoder(obs_output_t *, obs_encoder_t *) {
}
void obs_output_set_audio_encoder(obs_output_t *, obs_encoder_t *, size_t index) {
    attached.push_back(index);
}
signal_handler_t *obs_output_get_signal_handler(const obs_output_t *out) {
    return out->events;
}
proc_handler_t *obs_output_get_proc_handler(const obs_output_t *out) {
    return out->procedures;
}
bool obs_output_start(obs_output_t *) {
    ++starts;
    return true;
}
void obs_output_stop(obs_output_t *) {
}

// OBS filename formatting consults the global core, which the fake never boots.
char *os_generate_formatted_filename(const char *, bool, const char *format) {
    return bstrdup(format);
}
