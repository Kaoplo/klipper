#include "frontend/engine_worker.h"
#include "recording_engine/encoding/encoder_factory.h"

#include <filesystem>

namespace klipper {

EngineWorker::EngineWorker(QObject *parent) : QObject(parent), timer_(new QTimer(this)) {
    connect(timer_, &QTimer::timeout, this, &EngineWorker::poll);
}

void EngineWorker::finish() {
    emit stateChanged(state_);
    emit commandFinished();
}

void EngineWorker::initializeEngine(const RecordingConfig &config) {
    if (state_.busy()) {
        state_.message = "Stop both outputs before applying settings.";
        finish();
        return;
    }
    try {
        std::filesystem::create_directories(std::filesystem::u8path(config.replay_buffer_directory));
        const auto directory = std::filesystem::u8path(config.output_path).parent_path();
        if (!directory.empty())
            std::filesystem::create_directories(directory);
    } catch (const std::filesystem::filesystem_error &error) {
        state_.message = QString::fromUtf8(error.what());
        finish();
        return;
    }

    const bool restore = state_.initialized;
    shutdownEngine();
    if (engine_.initialize(config)) {
        current_config_ = config;
    } else if (restore && engine_.initialize(current_config_)) {
        state_.message = "Could not apply settings. Previous settings restored.";
    } else {
        state_.message = "Startup failed. Check OBS plugins and console, then retry.";
        finish();
        return;
    }

    QStringList encoders;
    for (const auto &encoder : EncoderFactory::enumerate_encoders())
        if (encoder.type == OBS_ENCODER_VIDEO)
            encoders.append(QString::fromUtf8(encoder.id));
    emit configured(current_config_, encoders);
    state_.initialized = true;
    state_.ready = engine_.captureReady();
    if (current_config_.capture_desktop_audio && !engine_.desktopAvailable())
        state_.audio = "Desktop audio unavailable. ";
    state_.audio += !current_config_.capture_microphone ? "Microphone off."
                    : engine_.microphoneAvailable()     ? "Microphone enabled."
                                                        : "Microphone unavailable.";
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
    bool changed = ready != state_.ready;
    state_.ready = ready;
    if (engine_.takeSaved() && (state_.saving || state_.saveTimedOut)) {
        state_.saveTimedOut = false;
        const auto path = engine_.lastReplayPath();
        std::error_code error;
        state_.message =
            !path.empty() && std::filesystem::is_regular_file(std::filesystem::u8path(path), error)
                ? "Saved clip: " + QString::fromStdString(path)
                : "Clip file unavailable. Check the replay directory.";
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
    engine_.shutdown();
    state_ = {};
}
} // namespace klipper
