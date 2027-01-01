// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "recording_engine/output/recording_output.h"

#include <iostream>

namespace klipper {

RecordingOutput::~RecordingOutput() {
    if (output_) {
        events_.disconnect();
        obs_output_release(output_);
    }
}

bool RecordingOutput::initialize(obs_encoder_t *video_encoder,
                                 const std::vector<obs_encoder_t *> &audio_encoders) {
    output_ = obs_output_create("ffmpeg_muxer", "FileOutput", nullptr, nullptr);
    if (!output_)
        return false;

    events_.connect(output_);
    obs_output_set_video_encoder(output_, video_encoder);
    for (size_t i = 0; i < audio_encoders.size(); ++i)
        obs_output_set_audio_encoder(output_, audio_encoders[i], i);

    return true;
}

bool RecordingOutput::initializeVideoEncoder() const {
    return output_ && obs_output_initialize_encoders(output_, OBS_OUTPUT_VIDEO);
}

bool RecordingOutput::start(const std::string &output_path) {
    if (!output_)
        return false;

    obs_data_t *settings = obs_data_create();
    obs_data_set_string(settings, "path", output_path.c_str());
    obs_output_update(output_, settings);
    obs_data_release(settings);

    if (!events_.start(output_)) {
        std::cerr << "failed to start recording: " << obs_output_get_last_error(output_) << std::endl;
        return false;
    }
    return true;
}

void RecordingOutput::stop() {
    if (output_) {
        obs_output_stop(output_);
    }
}
} // namespace klipper
