// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "output_settings.h"
#include "preferences.h"
#include "recording_engine/audio/audio_routing.h"
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace klipper {
static QLabel *labelWithHint(const QString &title, QWidget *field, const QString &hint) {
    auto *label = new QLabel(title + "  ⓘ");
    label->setBuddy(field);
    label->setToolTip(hint);
    field->setAccessibleDescription(hint);
    return label;
}

OutputSettings::OutputSettings() {
    auto *layout = new QVBoxLayout(this);
    auto group = [&](QString title, QString key, Fields &fields) {
        auto *box = new QGroupBox(title);
        layout->addWidget(box);
        auto *form = new QFormLayout(box);
        auto *row = new QHBoxLayout;
        auto *directory = fields.directory = new QLineEdit;
        directory->setObjectName(key + "Directory");
        auto *browse = new QPushButton("Browse…");
        browse->setAutoDefault(false);
        row->addWidget(directory);
        row->addWidget(browse);
        form->addRow("Directory", row);
        auto *pattern = fields.pattern = new QLineEdit;
        pattern->setObjectName(key + "Template");
        auto *label = labelWithHint("Filename template", pattern,
                                    "Filename placeholders\n"
                                    "%CCYY year    %MM month    %DD day\n"
                                    "%hh hour         %mm minute    %ss second");
        form->addRow(label, pattern);
        auto *preview = fields.preview = new QLabel;
        preview->setObjectName(key + "Preview");
        preview->setTextFormat(Qt::PlainText);
        preview->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        preview->setWordWrap(true);
        form->addRow("Preview", preview);
        connect(browse, &QPushButton::clicked, this, [this, directory, title] {
            auto path = QFileDialog::getExistingDirectory(this, title + " directory",
                                                          expandDirectory(directory->text()));
            if (!path.isEmpty())
                directory->setText(path);
        });
        auto validate = [this, directory, pattern, preview] {
            if (!QDir::isAbsolutePath(expandDirectory(directory->text())))
                preview->setText("Enter an absolute directory or a path starting with ~/.");
            else if (!validTemplate(pattern->text()))
                preview->setText("Use an MP4 filename with valid placeholders and no path separators.");
            else
                preview->setText(previewFilename(pattern->text()));
            emit changed();
        };
        connect(pattern, &QLineEdit::textChanged, this, validate);
        connect(directory, &QLineEdit::textChanged, this, validate);
        return form;
    };
    group("Recording", "recording", recording_);
    auto *form = group("Replay Buffer", "replay", replay_);
    seconds_ = new QSpinBox;
    seconds_->setObjectName("seconds");
    seconds_->setRange(1, 3600);
    seconds_->setSuffix(" seconds");
    seconds_->setSpecialValueText("1 second");
    auto *lengthLabel = labelWithHint("Replay length", seconds_,
                                      "How many seconds of recent footage to keep.\n"
                                      "Clip length is approximate because each clip starts on a keyframe.");
    form->addRow(lengthLabel, seconds_);
    connect(seconds_, &QSpinBox::valueChanged, this, &OutputSettings::changed);
    estimate_ = new QLabel;
    form->addRow("Estimated memory", estimate_);
    layout->addStretch();
}
void OutputSettings::load(const RecordingConfig &c) {
    recording_.directory->setText(QString::fromStdString(c.recording_directory));
    recording_.pattern->setText(QString::fromStdString(c.recording_template));
    replay_.directory->setText(QString::fromStdString(c.replay_buffer_directory));
    replay_.pattern->setText(QString::fromStdString(c.replay_template));
    seconds_->setValue(c.replay_buffer_max_time_sec);
}
bool OutputSettings::valid() const {
    for (auto fields : {recording_, replay_})
        if (!QDir::isAbsolutePath(expandDirectory(fields.directory->text())) ||
            !validTemplate(fields.pattern->text()))
            return false;
    return true;
}
void OutputSettings::apply(RecordingConfig &c) const {
    c.recording_directory = expandDirectory(recording_.directory->text()).toStdString();
    c.recording_template = recording_.pattern->text().toStdString();
    c.replay_buffer_directory = expandDirectory(replay_.directory->text()).toStdString();
    c.replay_template = replay_.pattern->text().toStdString();
    c.replay_buffer_max_time_sec = seconds_->value();
}
void OutputSettings::updateEstimate(const RecordingConfig &c) {
    estimate_->setText(QString("~%1 MB").arg(qCeil(replayMegabytes(c))));
}
} // namespace klipper
