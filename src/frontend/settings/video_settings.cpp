// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "video_settings.h"
#include "preferences.h"
#include <QComboBox>
#include <QCheckBox>
#include <QPushButton>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QSpinBox>
#include <QVBoxLayout>

namespace klipper {
static QString dimensions(QSize size) {
    return QString("%1 × %2").arg(size.width()).arg(size.height());
}

VideoSettings::VideoSettings(const RecordingConfig &c, const EncoderChoices &encoders) {
    auto *layout = new QVBoxLayout(this);
    capture_ = new QGroupBox("Screen Capture");
    layout->addWidget(capture_);
    auto *captureLayout = new QVBoxLayout(capture_);
    remember_ = new QCheckBox("Remember screen selection  ⓘ");
    remember_->setObjectName("rememberScreen");
    remember_->setToolTip("If ticked the screen selection window won't appear every time.\n"
                          "This is not 100\% consistent and can sometimes still ask.");
    captureLayout->addWidget(remember_);
    auto *actions = new QHBoxLayout;
    captureLayout->addLayout(actions);
    select_ = new QPushButton("Select Screen");
    select_->setObjectName("selectScreen");
    select_->setAutoDefault(false);
    select_->setCheckable(true);
    select_->setToolTip("Ask for a new screen when you save settings.");
    forget_ = new QPushButton("Forget Selection");
    forget_->setObjectName("forgetSelection");
    forget_->setAutoDefault(false);
    forget_->setToolTip("Clear Klipper's saved selection and turn off remembering when you save.\n"
                        "Desktop portal permissions are unchanged.");
    actions->addWidget(select_);
    actions->addWidget(forget_);
    connect(select_, &QPushButton::toggled, this,
            [this](bool selected) { select_->setText(selected ? "Choose on Save" : "Select Screen"); });
    connect(forget_, &QPushButton::clicked, this, [this] {
        remember_->setChecked(false);
        select_->setChecked(true);
    });
    setScreenCapture(false, false);

    auto *video = new QGroupBox("Resolution");
    layout->addWidget(video);
    auto *form = new QFormLayout(video);
    const QSize native(c.base_width, c.base_height);
    form->addRow("Base resolution", new QLabel(dimensions(native) + " (Native)"));
    resolution_ = new QComboBox;
    resolution_->setObjectName("resolution");
    for (auto size : resolutions(native))
        resolution_->addItem(dimensions(size) + (size == native ? " (Native)" : ""), size);
    form->addRow("Output resolution", resolution_);
    fps_ = new QSpinBox;
    fps_->setObjectName("fps");
    fps_->setRange(10, 240);
    fps_->setSuffix(" fps");
    form->addRow("Frame rate", fps_);

    auto *encoding = new QGroupBox("Encoding");
    layout->addWidget(encoding);
    form = new QFormLayout(encoding);
    encoder_ = new QComboBox;
    encoder_->setObjectName("videoEncoder");
    encoder_->setPlaceholderText("Select an available encoder");
    for (const auto &option : encoders)
        encoder_->addItem(option.label, option.id);
    form->addRow("Video encoder", encoder_);
    videoRate_ = new QSpinBox;
    videoRate_->setRange(100, 100000);
    videoRate_->setSingleStep(100);
    videoRate_->setSuffix(" kbps");
    form->addRow("Video bitrate", videoRate_);
    audioRate_ = new QComboBox;
    for (int rate : {64, 96, 128, 160, 192, 224, 256, 320})
        audioRate_->addItem(QString("%1 kbps").arg(rate), rate);
    form->addRow("Audio bitrate per track", audioRate_);
    layout->addStretch();
    connect(encoder_, &QComboBox::currentIndexChanged, this, &VideoSettings::changed);
    connect(videoRate_, &QSpinBox::valueChanged, this, &VideoSettings::changed);
    connect(audioRate_, &QComboBox::currentIndexChanged, this, &VideoSettings::changed);
}

void VideoSettings::setScreenCapture(bool pipeWire, bool hasSelection) {
    capture_->setVisible(pipeWire);
    forget_->setEnabled(hasSelection);
}

bool VideoSettings::selectScreenRequested() const {
    return !capture_->isHidden() && select_->isChecked();
}

void VideoSettings::load(const RecordingConfig &c) {
    remember_->setChecked(c.remember_screen);
    select_->setChecked(false);
    resolution_->setCurrentIndex(qMax(0, resolution_->findData(QSize(c.output_width, c.output_height))));
    encoder_->setCurrentIndex(encoder_->findData(QString::fromStdString(c.video_encoder_id)));
    fps_->setValue(c.fps_num);
    videoRate_->setValue(c.video_bitrate_kbps);
    int index = audioRate_->findData(c.audio_bitrate_kbps);
    audioRate_->setCurrentIndex(index < 0 ? audioRate_->findData(128) : index);
}
bool VideoSettings::valid() const {
    return encoder_->currentIndex() >= 0 && resolution_->currentIndex() >= 0;
}
void VideoSettings::apply(RecordingConfig &c) const {
    c.remember_screen = remember_->isChecked();
    auto size = resolution_->currentData().toSize();
    c.output_width = size.width();
    c.output_height = size.height();
    c.fps_num = fps_->value();
    c.video_encoder_id = encoder_->currentData().toString().toStdString();
    c.video_bitrate_kbps = videoRate_->value();
    c.audio_bitrate_kbps = audioRate_->currentData().toInt();
}
} // namespace klipper
