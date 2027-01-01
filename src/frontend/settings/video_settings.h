// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "frontend/encoder_choice.h"
#include "recording_engine/config/recording_config.h"
#include <QWidget>
class QCheckBox;
class QGroupBox;
class QPushButton;
class QComboBox;
class QSpinBox;

namespace klipper {
class VideoSettings : public QWidget {
    Q_OBJECT
public:
    VideoSettings(const RecordingConfig &config, const EncoderChoices &encoders);
    void load(const RecordingConfig &config);
    void apply(RecordingConfig &config) const;
    bool valid() const;
    void setScreenCapture(bool pipeWire, bool hasSelection);
    bool selectScreenRequested() const;
signals:
    void changed();

private:
    QGroupBox *capture_;
    QCheckBox *remember_;
    QPushButton *select_, *forget_;
    QComboBox *resolution_, *encoder_, *audioRate_;
    QSpinBox *fps_, *videoRate_;
};
} // namespace klipper
