// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "frontend/engine_worker.h"
#include "recording_engine/encoding/encoder_factory.h"

#include "settings/preferences.h"
#include <QStandardPaths>
#include <QTemporaryFile>
#include <QDir>
#include <filesystem>

namespace klipper {

EngineWorker::EngineWorker(QObject *parent) : QObject(parent), timer_(new QTimer(this)) {
    connect(timer_, &QTimer::timeout, this, &EngineWorker::poll);
}

void EngineWorker::finish() {
    emit stateChanged(state_);
    emit commandFinished();
}

void EngineWorker::refreshDevices() {
    if (state_.initialized)
        emit devicesAvailable(AudioCaptureSource::devices(false), AudioCaptureSource::devices(true));
}

bool EngineWorker::syncSelection() {
    if (!state_.pipeWire || !current_config_.remember_screen)
        return false;
    // The plugin updates its settings asynchronously, after OBS signals save.
    auto token = engine_.screenRestoreToken();
    if (token == observedToken_)
        return false;
    observedToken_ = token;
    const bool saved = storeRestoreToken(token);
    state_.hasSelection = saved && !token.empty();
    if (!saved)
        state_.message = "Could not update the screen selection. Check settings file permissions.";
    return true;
}

void EngineWorker::initializeEngine(const RecordingConfig &config, bool persist, bool selectScreen) {
    if (state_.busy()) {
        state_.message = "Stop both outputs before applying settings.";
        finish();
        return;
    }
    if (!config.capture_desktop_audio && !config.capture_microphone &&
        QStandardPaths::findExecutable("ffmpeg").isEmpty()) {
        state_.message = "Video-only output requires FFmpeg. Install ffmpeg or enable audio.";
        finish();
        return;
    }
    for (const auto &directory : {config.recording_directory, config.replay_buffer_directory}) {
        QDir dir(QString::fromStdString(directory));
        QTemporaryFile probe(dir.filePath(".klipper-XXXXXX"));
        if (!dir.mkpath(".") || !probe.open()) {
            state_.message = "Cannot create or write to " + dir.path();
            finish();
            return;
        }
    }

    const bool restore = state_.initialized;
    shutdownEngine();
    auto token = config.remember_screen && !selectScreen ? loadRestoreToken() : std::string{};
    if (engine_.initialize(config, token)) {
        current_config_ = config;
        if (persist && !savePreferences(config))
            state_.message = "Settings applied, but could not be saved to disk.";
    } else if (restore && engine_.initialize(current_config_, token)) {
        state_.message = "Could not apply settings. Previous settings restored.";
    } else {
        state_.message = "Startup failed. Check OBS plugins and console, then retry.";
        finish();
        return;
    }

    EncoderChoices encoders;
    bool hasH264 = false;
    for (const auto &option : EncoderFactory::videoOptions()) {
        encoders.append({QString::fromStdString(option.id), QString::fromStdString(option.label)});
        hasH264 |= option.automaticCandidate;
    }
    if (hasH264)
        encoders.prepend({EncoderFactory::automatic, "Automatic (H.264)"});
    emit configured(current_config_, encoders);
    state_.initialized = true;
    state_.pipeWire = engine_.usesPipeWire();
    if (state_.pipeWire) {
        // Treat a submitted token as spent, even if the portal is cancelled.
        // OBS initially echoes the input in its settings. Only save a replacement.
        observedToken_ = token;
        if ((!token.empty() || selectScreen) && !storeRestoreToken({}))
            state_.message = "Could not clear the screen selection. Check settings file permissions.";
        syncSelection();
    }
    state_.ready = engine_.captureReady();
    if (current_config_.capture_desktop_audio && !engine_.desktopAvailable())
        state_.audio = "Desktop audio unavailable.";
    timer_->start(100);
    finish();
}

void EngineWorker::execute(Command command) {
    state_.message.clear();
    switch (command) {
    case Command::StartRecording:
        if (state_.recording)
            break;
        state_.recording = engine_.startRecording();
        if (!state_.recording)
            state_.message = "Recording failed to start. Check capture, encoder and output directory.";
        break;
    case Command::StopRecording:
        if (state_.recording && !state_.stoppingRecording) {
            state_.stoppingRecording = true;
            engine_.stopRecording();
        }
        break;
    case Command::StartReplay:
        if (state_.replay)
            break;
        state_.replay = engine_.startReplayBuffer();
        if (!state_.replay)
            state_.message = "Replay failed to start. Check capture and encoder.";
        break;
    case Command::StopReplay:
        if (state_.replay && !state_.stoppingReplay && !state_.saving) {
            state_.stoppingReplay = true;
            engine_.stopReplayBuffer();
        }
        break;
    case Command::Save:
        if (state_.saving || state_.saveTimedOut || state_.stoppingReplay)
            break;
        state_.saving = engine_.saveReplay();
        if (state_.saving)
            saveTimer_.start();
        else
            state_.message = "Could not request clip save.";
        break;
    }
    finish();
}

void EngineWorker::poll() {
    const bool ready = engine_.captureReady();
    bool changed = syncSelection() || ready != state_.ready;
    state_.ready = ready;
    if (auto saved = engine_.takeSaved(); saved && (state_.saving || state_.saveTimedOut)) {
        state_.saveTimedOut = false;
        const auto path = engine_.lastReplayPath();
        std::error_code error;
        state_.message =
            !path.empty() && std::filesystem::is_regular_file(std::filesystem::u8path(path), error)
                ? "Saved clip: " + QString::fromStdString(path)
                : "Clip file unavailable. Check the replay directory.";
        if (!*saved)
            state_.message = "Could not remove the silent clip track. Check FFmpeg and disk space.";
        state_.saving = false;
        changed = true;
    }
    if (auto code = engine_.takeRecordingStop()) {
        if (*code || !state_.stoppingRecording)
            state_.message = QString("Recording stopped (OBS %1). Check disk space and encoder.").arg(*code);
        state_.recording = state_.stoppingRecording = false;
        changed = true;
    }
    if (auto code = engine_.takeReplayStop()) {
        if (*code || !state_.stoppingReplay || state_.saving)
            state_.message = QString("Replay stopped (OBS %1). Check clip files and disk space.").arg(*code);
        state_.saveTimedOut = false;
        state_.saving = state_.replay = state_.stoppingReplay = false;
        changed = true;
    }
    if (state_.saving && saveTimer_.elapsed() >= 30000) {
        // Never attribute a late signal to another request on this buffer.
        state_.saving = false;
        state_.saveTimedOut = true;
        changed = true;
    }
    if (changed)
        emit stateChanged(state_);
}

void EngineWorker::shutdownEngine() {
    timer_->stop();
    syncSelection();
    observedToken_.clear();
    engine_.shutdown();
    state_ = {};
}
} // namespace klipper
