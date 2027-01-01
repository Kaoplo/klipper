// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "recording_engine/config/recording_config.h"
#include "recording_engine/capture/audio_capture_source.h"
#include <QWidget>
class QComboBox;
class QCheckBox;
class QButtonGroup;
class QLabel;
class QGroupBox;
namespace klipper {
class AudioSettings : public QWidget {
    Q_OBJECT
public:
    AudioSettings();
    void load(const RecordingConfig &config);
    void apply(RecordingConfig &config) const;
    void setDevices(const AudioDevices &desktop, const AudioDevices &microphones);
signals:
    void changed();

private:
    void updateTracks();
    QComboBox *desktop_, *mic_;
    QCheckBox *desktopOn_, *micOn_;
    QButtonGroup *mode_;
    QGroupBox *tracks_;
    QLabel *summary_;
};
} // namespace klipper
