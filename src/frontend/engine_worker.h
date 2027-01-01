// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "frontend/encoder_choice.h"
#include "recording_engine/capture/audio_capture_source.h"
#include "recording_engine/recording_engine.h"
#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

namespace klipper {
enum class Command { StartRecording, StopRecording, StartReplay, StopReplay, Save };

struct EngineState {
    bool initialized = false;
    bool ready = false;
    bool pipeWire = false;
    bool hasSelection = false;
    bool recording = false;
    bool replay = false;
    bool stoppingRecording = false;
    bool stoppingReplay = false;
    bool saving = false;
    bool saveTimedOut = false;
    QString audio;
    QString message;
    bool busy() const { return recording || replay || stoppingRecording || stoppingReplay || saving; }
};

class EngineWorker : public QObject {
    Q_OBJECT
public:
    explicit EngineWorker(const RuntimePaths &paths, QObject *parent = nullptr);
    void initializeEngine(const RecordingConfig &config, bool persist = false, bool selectScreen = false);
    void refreshDevices();
    void execute(Command command);
    void shutdownEngine();

signals:
    void devicesAvailable(AudioDevices desktop, AudioDevices microphones);
    void configured(RecordingConfig config, EncoderChoices encoders);
    void stateChanged(EngineState state);
    void commandFinished();

private:
    bool syncSelection();
    std::string observedToken_;
    void poll();
    void finish();
    RecordingEngine engine_;
    RecordingConfig current_config_;
    EngineState state_;
    QTimer *timer_;
    QElapsedTimer saveTimer_;
};
} // namespace klipper
Q_DECLARE_METATYPE(klipper::EngineState)
Q_DECLARE_METATYPE(klipper::RecordingConfig)

Q_DECLARE_METATYPE(klipper::AudioDevices)
