//
// Created by kaoplo on 2026. 07. 30..
//

#pragma once

#include "recording_engine/config/recording_config.h"

#include <obs/obs.h>

#include <vector>

namespace klipper {

class EncoderFactory {
public:
    static constexpr const char *automatic = "auto";
    struct VideoOption {
        std::string id;
        std::string label;
        bool automaticCandidate;
    };

    static std::vector<VideoOption> videoOptions();
    static obs_encoder_t *createVideoEncoder(const RecordingConfig &config);
    static obs_encoder_t *createAudioEncoder(const RecordingConfig &config, size_t mixer);
};

} // namespace klipper