// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "frontend/settings_window.h"
#include "settings/audio_settings.h"
#include "settings/shortcut_settings.h"
#include "settings/video_settings.h"
#include "settings/output_settings.h"
#include "settings/preferences.h"
#include <QDialogButtonBox>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

namespace klipper {
SettingsPopup::SettingsPopup(const RecordingConfig &config, const EncoderChoices &encoders, QWidget *parent,
                             GlobalShortcuts *shortcuts)
    : QDialog(parent), config_(config) {
    setWindowTitle("Settings");
    resize(580, 510);
    auto *layout = new QVBoxLayout(this);
    auto *tabs = new QTabWidget;
    layout->addWidget(tabs);
    video_ = new VideoSettings(config, encoders);
    audio_ = new AudioSettings;
    output_ = new OutputSettings;
    tabs->addTab(video_, "Video");
    tabs->addTab(audio_, "Audio");
    tabs->addTab(output_, "Output");
    tabs->addTab(new ShortcutSettings(shortcuts), "Shortcuts");
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel |
                                         QDialogButtonBox::RestoreDefaults);
    layout->addWidget(buttons);
    save_ = buttons->button(QDialogButtonBox::Save);
    save_->setDefault(true);
    connect(buttons, &QDialogButtonBox::accepted, this, [this] {
        updateForm();
        if (save_->isEnabled()) {
            emit configSaved(config_, video_->selectScreenRequested());
            accept();
        }
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(buttons->button(QDialogButtonBox::RestoreDefaults), &QPushButton::clicked, this,
            [this] { load(defaultsFor(QSize(config_.base_width, config_.base_height))); });
    load(config);
    connect(video_, &VideoSettings::changed, this, &SettingsPopup::updateForm);
    connect(audio_, &AudioSettings::changed, this, &SettingsPopup::updateForm);
    connect(output_, &OutputSettings::changed, this, &SettingsPopup::updateForm);
}
void SettingsPopup::setScreenCapture(bool pipeWire, bool hasSelection) {
    video_->setScreenCapture(pipeWire, hasSelection);
}

void SettingsPopup::setDevices(const AudioDevices &desktop, const AudioDevices &microphones) {
    audio_->setDevices(desktop, microphones);
}
void SettingsPopup::load(const RecordingConfig &config) {
    video_->load(config);
    audio_->load(config);
    output_->load(config);
    updateForm();
}
void SettingsPopup::updateForm() {
    video_->apply(config_);
    audio_->apply(config_);
    output_->apply(config_);
    output_->updateEstimate(config_);
    save_->setEnabled(video_->valid() && output_->valid());
}
} // namespace klipper
