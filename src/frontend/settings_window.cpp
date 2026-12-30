//
// Created by kaoplo on 8/12/26.
//

#include "frontend/settings_window.h"

#include <QPushButton>
#include <QComboBox>
#include <QSpinBox>

namespace klipper {

SettingsPopup::SettingsPopup(const RecordingConfig &config, const EncoderChoices &encoders, QWidget *parent)
    : QDialog(parent) {
    config_ = config;
    setWindowFlags(Qt::Window);

    setWindowTitle("Settings");
    resize(300, 150);
    form_ = new QFormLayout(this);

    res_opt_ = new QComboBox(this);
    res_opt_->addItem(QString("%1x%2").arg(config.output_width).arg(config.output_height));
    res_opt_->setEnabled(false);

    video_enc_opt_ = new QComboBox(this);
    for (const auto &option : encoders)
        video_enc_opt_->addItem(option.label, option.id);
    const auto id = QString::fromStdString(config.video_encoder_id);
    video_enc_opt_->setPlaceholderText("Select an available encoder");
    video_enc_opt_->setCurrentIndex(video_enc_opt_->findData(id));

    fps_opt_ = new QSpinBox(this);
    fps_opt_->setRange(10, 240);
    fps_opt_->setSingleStep(1);
    fps_opt_->setValue(config_.fps_num);
    fps_opt_->setSuffix(" fps");

    bitrate_opt_ = new QSpinBox(this);
    bitrate_opt_->setRange(100, 100000);
    bitrate_opt_->setSingleStep(100);
    bitrate_opt_->setValue(config_.video_bitrate_kbps);
    bitrate_opt_->setSuffix(" kbps");

    close_button_ = new QPushButton("Cancel", this);
    save_button_ = new QPushButton("Save and close", this);

    form_->addRow("Resolution: ", res_opt_);
    form_->addRow("Video Encoder: ", video_enc_opt_);
    form_->addRow("FPS: ", fps_opt_);
    form_->addRow("Bitrate: ", bitrate_opt_);
    form_->addRow(close_button_, save_button_);

    save_button_->setEnabled(video_enc_opt_->currentIndex() >= 0);
    connect(video_enc_opt_, &QComboBox::currentIndexChanged, this,
            [this](int index) { save_button_->setEnabled(index >= 0); });
    connect(save_button_, &QPushButton::clicked, this, &SettingsPopup::onSaveClicked);
    connect(close_button_, &QPushButton::clicked, this, &QDialog::reject);
}

void SettingsPopup::onSaveClicked() {
    config_.fps_num = fps_opt_->value();
    config_.video_bitrate_kbps = bitrate_opt_->value();
    config_.video_encoder_id = video_enc_opt_->currentData().toString().toStdString();
    emit configSaved(config_);
    accept();
}

} // namespace klipper