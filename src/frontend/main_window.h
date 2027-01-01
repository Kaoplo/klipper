// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "frontend/engine_worker.h"

#include <QMainWindow>
#include <QThread>

class QLabel;
class QPushButton;
class QComboBox;

namespace klipper {

class GlobalShortcuts;
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(const RuntimePaths &paths, QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void initialize(const RecordingConfig &config, bool persist = false, bool selectScreen = false);
    void send(Command command);
    void render();
    EngineState state_;
    EncoderChoices encoders_;
    bool pending_ = false;
    void setupUi();
    void setupShortcuts();
    GlobalShortcuts *shortcuts_ = nullptr;
    void showAbout();
    RecordingConfig current_config_, defaults_;

    QThread worker_thread_;
    EngineWorker *worker_ = nullptr;

    QLabel *status_label_ = nullptr;
    QPushButton *record_button_ = nullptr;
    QPushButton *replay_button_ = nullptr;
    QPushButton *save_clip_button_ = nullptr;
    QPushButton *open_settings_ = nullptr;
};

} // namespace klipper
