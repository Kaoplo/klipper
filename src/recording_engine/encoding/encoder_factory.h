// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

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