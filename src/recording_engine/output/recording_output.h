//
// Created by kaoplo on 2026. 07. 30..
//

#pragma once

#include "output_events.h"

#include <string>
#include <vector>

namespace klipper {

class RecordingOutput {
public:
    ~RecordingOutput();

    bool initialize(obs_encoder_t *video_encoder, const std::vector<obs_encoder_t *> &audio_encoders);
    bool initializeVideoEncoder() const;
    bool start(const std::string &output_path);
    void stop();

    OutputEvents &events() { return events_; }

private:
    OutputEvents events_;
    obs_output_t *output_ = nullptr;
};
} // namespace klipper