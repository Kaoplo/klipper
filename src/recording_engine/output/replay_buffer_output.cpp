// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "recording_engine/output/replay_buffer_output.h"

#include <iostream>

namespace klipper {

ReplayBufferOutput::~ReplayBufferOutput() {
    if (output_) {
        events_.disconnect();
        obs_output_release(output_);
    }
}

bool ReplayBufferOutput::initialize(obs_encoder_t *video_encoder,
                                    const std::vector<obs_encoder_t *> &audio_encoders,
                                    const std::string &directory, const std::string &format,
                                    const std::string &extension, int max_time_sec, int max_size_mb) {
    output_ = obs_output_create("replay_buffer", "ReplayBuffer", nullptr, nullptr);
    if (!output_)
        return false;

    obs_data_t *settings = obs_data_create();
    obs_data_set_string(settings, "directory", directory.c_str());
    obs_data_set_string(settings, "format", format.c_str());
    obs_data_set_string(settings, "extension", extension.c_str());
    obs_data_set_int(settings, "max_time_sec", max_time_sec);
    obs_data_set_int(settings, "max_size_mb", max_size_mb);
    obs_output_update(output_, settings);
    obs_data_release(settings);

    events_.connect(output_, true);
    obs_output_set_video_encoder(output_, video_encoder);
    for (size_t i = 0; i < audio_encoders.size(); ++i)
        obs_output_set_audio_encoder(output_, audio_encoders[i], i);

    return true;
}

bool ReplayBufferOutput::start() {
    if (!output_)
        return false;

    if (!events_.start(output_)) {
        std::cerr << "failed to start replay buffer: " << obs_output_get_last_error(output_) << std::endl;
        return false;
    }
    return true;
}

void ReplayBufferOutput::stop() const {
    if (output_) {
        obs_output_stop(output_);
    }
}

bool ReplayBufferOutput::saveReplay() {
    if (!output_)
        return false;

    proc_handler_t *ph = obs_output_get_proc_handler(output_);
    calldata_t cd = {};
    bool ok = proc_handler_call(ph, "save", &cd);
    calldata_free(&cd);
    return ok;
}

std::string ReplayBufferOutput::lastReplayPath() const {
    if (!output_)
        return {};
    proc_handler_t *ph = obs_output_get_proc_handler(output_);
    calldata_t cd = {};
    proc_handler_call(ph, "get_last_replay", &cd);
    const char *path = calldata_string(&cd, "path");
    std::string result = path ? path : "";
    calldata_free(&cd);
    return result;
}
} // namespace klipper