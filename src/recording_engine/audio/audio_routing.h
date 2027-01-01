// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "recording_engine/config/recording_config.h"
#include <algorithm>
#include <cmath>

namespace klipper {

// Each bit selects an OBS mixer. Mixer zero becomes the first audio track.
struct AudioRouting {
    uint32_t desktopMask;
    uint32_t microphoneMask;
    unsigned tracks;
};

inline AudioRouting audioRouting(const RecordingConfig &config) {
    if (!config.capture_desktop_audio)
        return config.capture_microphone ? AudioRouting{0, 1, 1} : AudioRouting{0, 0, 0};
    if (!config.capture_microphone)
        return {1, 0, 1};
    if (config.track_mode == AudioTrackMode::MixedAndSeparate)
        return {0b011, 0b101, 3};
    if (config.track_mode == AudioTrackMode::Separate)
        return {0b01, 0b10, 2};
    return {1, 1, 1};
}

inline double replayMegabytes(const RecordingConfig &config) {
    const double kbps = config.video_bitrate_kbps + audioRouting(config).tracks * config.audio_bitrate_kbps;
    return kbps * config.replay_buffer_max_time_sec / 8000.0;
}

inline int replayLimitMB(const RecordingConfig &config) {
    // Allow room for bitrate variation and keyframes at short durations.
    return std::max(16, static_cast<int>(std::ceil(replayMegabytes(config) * 1.25)));
}
} // namespace klipper
