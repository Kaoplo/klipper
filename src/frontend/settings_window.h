// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <QDialog>
#include "frontend/encoder_choice.h"
#include "recording_engine/config/recording_config.h"
#include "recording_engine/capture/audio_capture_source.h"

namespace klipper {
class GlobalShortcuts;
class VideoSettings;
class AudioSettings;
class OutputSettings;

class SettingsPopup : public QDialog {
    Q_OBJECT
public:
    SettingsPopup(const RecordingConfig &config, const EncoderChoices &encoders, QWidget *parent = nullptr,
                  GlobalShortcuts *shortcuts = nullptr);
    void setScreenCapture(bool pipeWire, bool hasSelection);
    void setDevices(const AudioDevices &desktop, const AudioDevices &microphones);
signals:
    void configSaved(const RecordingConfig &config, bool selectScreen);

private:
    void load(const RecordingConfig &config);
    void updateForm();
    RecordingConfig config_;
    VideoSettings *video_;
    AudioSettings *audio_;
    OutputSettings *output_;
    QPushButton *save_;
};
} // namespace klipper
