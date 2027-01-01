// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "audio_settings.h"
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QRadioButton>
#include <QVBoxLayout>

namespace klipper {
AudioSettings::AudioSettings() {
    auto *layout = new QVBoxLayout(this);
    auto source = [&](QString title, QString key, QCheckBox *&toggle, QComboBox *&device) {
        auto *box = new QGroupBox(title);
        layout->addWidget(box);
        auto *form = new QFormLayout(box);
        toggle = new QCheckBox("Capture " + title.toLower());
        toggle->setObjectName(key + "Enabled");
        device = new QComboBox;
        device->setObjectName(key + "Device");
        device->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        device->setMinimumContentsLength(25);
        device->addItem("System Default", "default");
        form->addRow(toggle);
        form->addRow("Device", device);
        connect(toggle, &QCheckBox::toggled, device, &QWidget::setEnabled);
        connect(toggle, &QCheckBox::toggled, this, &AudioSettings::updateTracks);
    };
    source("Desktop Audio", "desktop", desktopOn_, desktop_);
    source("Microphone", "mic", micOn_, mic_);
    tracks_ = new QGroupBox("Audio tracks");
    auto *options = new QVBoxLayout(tracks_);
    mode_ = new QButtonGroup(this);
    for (auto label : {"Single track", "Separate tracks", "Mixed and separate tracks"}) {
        auto *button = new QRadioButton(label);
        mode_->addButton(button, mode_->buttons().size());
        options->addWidget(button);
    }
    connect(mode_, &QButtonGroup::idClicked, this, &AudioSettings::updateTracks);
    layout->addWidget(tracks_);
    summary_ = new QLabel;
    summary_->setMinimumHeight(fontMetrics().lineSpacing() * 3);
    layout->addWidget(summary_);
    layout->addStretch();
}

static void selectDevice(QComboBox *box, const QString &id) {
    if (box->findData(id) < 0)
        box->addItem("Unavailable device (" + id + ")", id);
    box->setCurrentIndex(box->findData(id));
}

void AudioSettings::setDevices(const AudioDevices &desktop, const AudioDevices &microphones) {
    auto fill = [](QComboBox *box, const AudioDevices &items) {
        const auto id = box->currentData().toString();
        box->clear();
        box->addItem("System Default", "default");
        for (const auto &item : items)
            box->addItem(QString::fromStdString(item.name), QString::fromStdString(item.id));
        selectDevice(box, id);
    };
    fill(desktop_, desktop);
    fill(mic_, microphones);
}

void AudioSettings::load(const RecordingConfig &c) {
    mode_->button(int(c.track_mode))->setChecked(true);
    desktopOn_->setChecked(c.capture_desktop_audio);
    micOn_->setChecked(c.capture_microphone);
    desktop_->setEnabled(c.capture_desktop_audio);
    mic_->setEnabled(c.capture_microphone);
    selectDevice(desktop_, QString::fromStdString(c.desktop_audio_device_id));
    selectDevice(mic_, QString::fromStdString(c.microphone_device_id));
    updateTracks();
}

void AudioSettings::updateTracks() {
    const bool desktop = desktopOn_->isChecked(), mic = micOn_->isChecked();
    tracks_->setEnabled(desktop && mic);
    if (!desktop || !mic)
        summary_->setText(desktop ? "Track 1   Desktop"
                          : mic   ? "Track 1   Microphone"
                                  : "Video only. FFmpeg needs temporary space for a second copy.");
    else if (mode_->checkedId() == int(AudioTrackMode::MixedAndSeparate))
        summary_->setText("Track 1   Desktop + microphone\nTrack 2   Desktop\nTrack 3   Microphone");
    else if (mode_->checkedId() == int(AudioTrackMode::Separate))
        summary_->setText("Track 1   Desktop\nTrack 2   Microphone");
    else
        summary_->setText("Track 1   Desktop + microphone");
    emit changed();
}
void AudioSettings::apply(RecordingConfig &c) const {
    c.capture_desktop_audio = desktopOn_->isChecked();
    c.capture_microphone = micOn_->isChecked();
    c.desktop_audio_device_id = desktop_->currentData().toString().toStdString();
    c.microphone_device_id = mic_->currentData().toString().toStdString();
    c.track_mode = AudioTrackMode(mode_->checkedId());
}
} // namespace klipper
