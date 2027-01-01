// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "output_events.h"

#include <string>
#include <vector>

namespace klipper {

class ReplayBufferOutput {
public:
    ~ReplayBufferOutput();

    bool initialize(obs_encoder_t *video_encoder, const std::vector<obs_encoder_t *> &audio_encoders,
                    const std::string &directory, const std::string &format, const std::string &extension,
                    int max_time_sec, int max_size_mb);

    bool start();
    void stop() const;

    // dump the contents of the buffer to a file, safe to call repeatedly
    bool saveReplay();

    [[nodiscard]] std::string lastReplayPath() const;

    OutputEvents &events() { return events_; }

private:
    OutputEvents events_;
    obs_output_t *output_ = nullptr;
};
} // namespace klipper
