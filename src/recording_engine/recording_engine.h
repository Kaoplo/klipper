// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "recording_engine/config/recording_config.h"
#include "recording_engine/core/obs_context.h"
#include "recording_engine/output/recording_output.h"
#include "recording_engine/output/replay_buffer_output.h"

#include <obs/obs.h>

#include <memory>

namespace klipper {

// The single entry point a frontend (or, for now, main.cpp) should
// need. Everything else under recording_engine/ is an implementation
// detail this class wires together.
//
// Both outputs share one video encoder and one AAC encoder per audio track.
//   RecordingConfig config;
//   config.recording_directory = "...";       // whatever the UI collected
//   RecordingEngine engine;
//   engine.initialize(config);
//   engine.startRecording();
//   engine.startReplayBuffer();       // both run at once
//   ...
//   engine.saveReplay();              // dump buffer to a file, keeps running
//   ...
//   engine.stopRecording();
//   engine.stopReplayBuffer();
//   engine.shutdown();

class RecordingEngine {
public:
    explicit RecordingEngine(const RuntimePaths &paths = RuntimePaths::native()) : paths_(paths) {}
    ~RecordingEngine();

    bool hasFFmpeg() const { return !paths_.ffmpeg.empty(); }

    // Capture permission and source dimensions may still be pending on success.
    bool initialize(const RecordingConfig &config, const std::string &restoreToken = {});
    bool usesPipeWire() const;
    std::string screenRestoreToken() const;

    // Releases everything and shuts libobs down.
    // safe to call even if initizalize partially or fully failed.
    void shutdown();

    // ---- file recording ----
    bool startRecording();
    void stopRecording();
    [[nodiscard]] bool isRecording() const { return recording_; };

    // ---- replay buffer ----
    // independent of recording
    bool startReplayBuffer();
    void stopReplayBuffer();
    [[nodiscard]] bool isReplayBufferActive() const { return replay_active_; }

    // dumps the current replay buffer contents to a file
    [[nodiscard]] bool saveReplay() const;
    [[nodiscard]] std::string lastReplayPath() const;

    bool captureReady() const;
    bool desktopAvailable() const { return desktop_audio_source_ != nullptr; }
    bool microphoneAvailable() const { return mic_source_ != nullptr; }
    std::optional<int> takeRecordingStop();
    std::optional<int> takeReplayStop();
    std::optional<bool> takeSaved();

private:
    bool setup(const std::string &restoreToken);
    bool setupVideoEncoder();
    const RuntimePaths paths_;
    RecordingConfig config_;
    ObsContext context_;

    obs_source_t *capture_source_ = nullptr;
    obs_encoder_t *video_encoder_ = nullptr;
    std::vector<obs_encoder_t *> audio_encoders_;

    obs_source_t *desktop_audio_source_ = nullptr;
    obs_source_t *mic_source_ = nullptr;

    std::unique_ptr<RecordingOutput> file_output_;
    std::unique_ptr<ReplayBufferOutput> replay_output_;

    std::string recording_path_;
    bool recording_ = false;
    bool replay_active_ = false;
};
} // namespace klipper
