// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "frontend/main_window.h"

#include "build_info.h"

#include <QClipboard>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QPlainTextEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QGuiApplication>
#include <QScreen>
#include <QLabel>
#include <QMetaObject>
#include <QPushButton>
#include <QShortcut>
#include <QApplication>
#include <QVBoxLayout>
#include <QWidget>
#include <QIcon>

#include "shortcuts/global_shortcuts.h"
#include "settings_window.h"
#include "settings/preferences.h"

namespace klipper {

MainWindow::MainWindow(const RuntimePaths &paths, QWidget *parent) : QMainWindow(parent) {
    const QScreen *screen = QGuiApplication::primaryScreen();
    const QSize pixelSize = screen->size() * screen->devicePixelRatio();
    defaults_ = defaultsFor(pixelSize);
    current_config_ = loadPreferences(defaults_);
    // Retrying a failed launch must respect an opt-out from screen persistence.
    defaults_.remember_screen = current_config_.remember_screen;

    setupUi();

    worker_ = new EngineWorker(paths);
    worker_->moveToThread(&worker_thread_);
    connect(&worker_thread_, &QThread::finished, worker_, &QObject::deleteLater);

    connect(worker_, &EngineWorker::configured, this, [this](RecordingConfig config, EncoderChoices choices) {
        current_config_ = config;
        encoders_ = choices;
    });
    connect(worker_, &EngineWorker::stateChanged, this, [this](EngineState state) {
        state_ = state;
        render();
    });
    connect(worker_, &EngineWorker::commandFinished, this, [this] {
        pending_ = false;
        render();
    });
    worker_thread_.start();
    initialize(current_config_);
    setupShortcuts();
}

MainWindow::~MainWindow() {
    QMetaObject::invokeMethod(worker_, &EngineWorker::shutdownEngine, Qt::BlockingQueuedConnection);
    worker_thread_.quit();
    worker_thread_.wait();
}

void MainWindow::initialize(const RecordingConfig &config, bool persist, bool selectScreen) {
    pending_ = true;
    render();
    status_label_->setText("Initializing capture. Watch for the screen sharing dialog.");
    QMetaObject::invokeMethod(
        worker_,
        [worker = worker_, config, persist, selectScreen] {
            worker->initializeEngine(config, persist, selectScreen);
        },
        Qt::QueuedConnection);
}

void MainWindow::send(Command command) {
    if (pending_)
        return;
    pending_ = true;
    render();
    QMetaObject::invokeMethod(
        worker_, [worker = worker_, command] { worker->execute(command); }, Qt::QueuedConnection);
}

void MainWindow::setupUi() {
    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);

    status_label_ = new QLabel("Starting up...", central);
    status_label_->setTextFormat(Qt::PlainText);
    layout->addWidget(status_label_);

    record_button_ = new QPushButton("Start Recording", central);
    replay_button_ = new QPushButton(central);
    save_clip_button_ = new QPushButton("Save Clip", central);
    open_settings_ = new QPushButton(central);
    layout->addWidget(record_button_);
    layout->addWidget(replay_button_);
    layout->addWidget(save_clip_button_);
    connect(record_button_, &QPushButton::clicked, this,
            [this] { send(state_.recording ? Command::StopRecording : Command::StartRecording); });
    connect(replay_button_, &QPushButton::clicked, this,
            [this] { send(state_.replay ? Command::StopReplay : Command::StartReplay); });
    connect(save_clip_button_, &QPushButton::clicked, this, [this] { send(Command::Save); });
    connect(open_settings_, &QPushButton::clicked, this, [this] {
        if (!state_.initialized || !state_.ready) {
            initialize(state_.initialized ? current_config_ : defaults_, false, state_.pipeWire);
            return;
        }
        SettingsPopup dialog(current_config_, encoders_, this, shortcuts_);
        dialog.setScreenCapture(state_.pipeWire, state_.hasSelection);
        connect(worker_, &EngineWorker::stateChanged, &dialog, [&dialog](const EngineState &state) {
            dialog.setScreenCapture(state.pipeWire, state.hasSelection);
        });
        connect(worker_, &EngineWorker::devicesAvailable, &dialog, &SettingsPopup::setDevices);
        QMetaObject::invokeMethod(worker_, &EngineWorker::refreshDevices, Qt::QueuedConnection);
        connect(&dialog, &SettingsPopup::configSaved, this,
                [this](const RecordingConfig &c, bool selectScreen) {
                    if (selectScreen || preferenceValues(c) != preferenceValues(current_config_))
                        initialize(c, true, selectScreen);
                });
        dialog.exec();
    });
    layout->addWidget(open_settings_);

    auto *about_button = new QPushButton("About", central);
    connect(about_button, &QPushButton::clicked, this, &MainWindow::showAbout);
    layout->addWidget(about_button);

    QIcon appIcon = QIcon::fromTheme(desktopId, QIcon(":/512.png"));
    setWindowIcon(appIcon);
    setCentralWidget(central);
    resize(320, 180);
    setWindowTitle(QString::fromUtf8(build::summary));
}

static void showLicenseText(QWidget *parent, bool notices) {
    QDialog viewer(parent);
    viewer.setWindowTitle(notices ? "Third-party notices" : "License");
    viewer.resize(720, 520);
    auto *layout = new QVBoxLayout(&viewer);
    auto *files = new QComboBox;
    files->addItem(viewer.windowTitle(), notices ? ":/THIRD_PARTY_NOTICES.md" : ":/LICENSE");
#ifdef KLIPPER_PORTABLE
    if (notices) {
        QDir root(QCoreApplication::applicationDirPath() + "/../share/licenses/klipper");
        if (root.exists("DEPENDENCIES.txt"))
            files->addItem("Dependency inventory", root.filePath("DEPENDENCIES.txt"));
        for (const auto &folder : {"components", "LICENSES"}) {
            QDir dir(root.filePath(folder));
            for (const auto &entry : dir.entryList(QDir::Files, QDir::Name))
                files->addItem(entry, dir.filePath(entry));
        }
    }
#endif
    layout->addWidget(files);
    files->setVisible(files->count() > 1);
    auto *text = new QPlainTextEdit;
    text->setReadOnly(true);
    layout->addWidget(text);
    auto loadText = [files, text] {
        QFile file(files->currentData().toString());
        text->setPlainText(file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll())
                                                          : file.errorString());
    };
    QObject::connect(files, &QComboBox::currentIndexChanged, text, loadText);
    loadText();
    viewer.exec();
}

void MainWindow::showAbout() {
    QDialog dialog(this);
    dialog.setWindowTitle("About klipper");
    auto *layout = new QVBoxLayout(&dialog);
    const auto details = QString::fromUtf8(build::details);
    auto *label = new QLabel(details, &dialog);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(label);

    auto *credits = new QLabel(QStringLiteral("Copyright © 2026–2027 Kaoplo\n"
                                              "Licensed under the GNU GPL v3 or later.\n\n"
                                              "Powered by libobs and the OBS Project."),
                               &dialog);
    credits->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(credits);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    auto *license = buttons->addButton("License", QDialogButtonBox::ActionRole);
    auto *notices = buttons->addButton("Third-party notices", QDialogButtonBox::ActionRole);
    connect(license, &QPushButton::clicked, &dialog, [&dialog] { showLicenseText(&dialog, false); });
    connect(notices, &QPushButton::clicked, &dialog, [&dialog] { showLicenseText(&dialog, true); });
    auto *copy = buttons->addButton("Copy build information", QDialogButtonBox::ActionRole);
    connect(copy, &QPushButton::clicked, &dialog,
            [details]() { QGuiApplication::clipboard()->setText(details); });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    dialog.exec();
}

void MainWindow::setupShortcuts() {
    shortcuts_ = new GlobalShortcuts(this);
    const QMap<QString, QPushButton *> buttons{{"toggle-recording", record_button_},
                                               {"save-clip", save_clip_button_},
                                               {"toggle-replay", replay_button_}};
    for (auto action : shortcutActions) {
        auto *local = new QShortcut(QKeySequence(action.keys), this);
        local->setAutoRepeat(false);
        connect(local, &QShortcut::activated, buttons.value(action.id), &QPushButton::click);
        connect(shortcuts_, &GlobalShortcuts::changed, this,
                [this, local, action] { local->setEnabled(shortcuts_->binding(action.id).isEmpty()); });
    }
    connect(shortcuts_, &GlobalShortcuts::activated, this, [buttons](const QString &id) {
        if (QApplication::activeModalWidget())
            return;
        if (auto *button = buttons.value(id))
            button->click();
    });
    shortcuts_->start();
}

void MainWindow::render() {
    record_button_->setText(state_.stoppingRecording ? "Stopping recording..."
                            : state_.recording       ? "Stop Recording"
                                                     : "Start Recording");
    replay_button_->setText(state_.stoppingReplay ? "Stopping replay..."
                            : state_.replay       ? "Stop Replay Buffer"
                                                  : "Start Replay Buffer");
    save_clip_button_->setText(state_.saving ? "Saving..." : "Save Clip");
    open_settings_->setText(!state_.initialized ? "Retry with Defaults"
                            : state_.ready      ? "Open Settings"
                                                : "Retry Capture");
    record_button_->setEnabled(!pending_ && !state_.stoppingRecording && (state_.recording || state_.ready));
    replay_button_->setEnabled(!pending_ && !state_.stoppingReplay && !state_.saving &&
                               (state_.replay || state_.ready));
    save_clip_button_->setEnabled(!pending_ && state_.replay && !state_.saveTimedOut &&
                                  !state_.stoppingReplay && !state_.saving);
    open_settings_->setEnabled(!pending_ && !state_.busy());

    QStringList lines;
    if (state_.initialized) {
        if (!state_.ready)
            lines << "Waiting for screen capture. Approve sharing or retry.";
        else if (!state_.busy())
            lines << "Ready.";
        if (state_.recording)
            lines << (state_.stoppingRecording ? "Finishing recording..." : "Recording");
        if (state_.replay)
            lines << (state_.stoppingReplay ? "Stopping replay..." : "Replay buffer running");
        if (!state_.audio.isEmpty())
            lines << state_.audio;
    }
    if (state_.saveTimedOut)
        lines << "Save unconfirmed. Check the replay directory or restart the buffer.";
    if (!state_.message.isEmpty())
        lines << state_.message;
    status_label_->setText(lines.join('\n'));
}
} // namespace klipper
