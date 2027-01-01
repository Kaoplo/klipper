// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QtTest>
#include "fake_obs.h"
#include "frontend/engine_worker.h"
#include "frontend/settings_window.h"
#include <QComboBox>
#include <QPushButton>
#include <QSpinBox>
#include <QDialogButtonBox>
#include <QButtonGroup>
#include <QTabWidget>
#include <QCheckBox>
#include <QLineEdit>
#include <QLabel>
#include <QFormLayout>
#include "frontend/settings/preferences.h"
#include "recording_engine/audio/audio_routing.h"

#if defined(KLIPPER_WAYLAND_CLIENT) && defined(ENABLE_WAYLAND)
#include <obs/obs-nix-platform.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

using namespace klipper;

class Regression : public QObject {
    Q_OBJECT
    QTemporaryDir directory;
    RecordingConfig config;
    RuntimePaths paths;
private slots:
    void initTestCase() {
        QVERIFY(directory.isValid());
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, directory.path());
        paths = RuntimePaths::native(directory.path().toStdString());
        config.replay_buffer_directory = directory.path().toStdString();
        config.recording_directory = directory.path().toStdString();
        config.base_width = 2560;
        config.base_height = 1440;
    }

#if defined(KLIPPER_WAYLAND_CLIENT) && defined(ENABLE_WAYLAND)
    void waylandDisplayPerSession() {
        const auto previous = obs_get_nix_platform();
        const auto socket = qgetenv("WAYLAND_SOCKET");
        const auto restore = qScopeGuard([&] {
            obs_set_nix_platform(previous);
            if (socket.isNull())
                qunsetenv("WAYLAND_SOCKET");
            else
                qputenv("WAYLAND_SOCKET", socket);
            fake::failure = fake::Failure::None;
        });
        obs_set_nix_platform(OBS_NIX_PLATFORM_WAYLAND);
        ObsContext context;
        for (auto failure : {fake::Failure::None, fake::Failure::Video, fake::Failure::None}) {
            // libwayland consumes the supplied socket. Fake OBS needs no compositor.
            int sockets[2];
            QVERIFY(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
            const auto closePeer = qScopeGuard([&] { close(sockets[1]); });
            qputenv("WAYLAND_SOCKET", QByteArray::number(sockets[0]));
            fake::failure = failure;
            QCOMPARE(context.initialize(config, paths), failure == fake::Failure::None);
            if (context.isInitialized()) {
                QVERIFY(obs_get_nix_platform_display() != nullptr);
                context.shutdown();
            }
            QVERIFY(obs_get_nix_platform_display() == nullptr);
            char byte;
            QCOMPARE(recv(sockets[1], &byte, 1, MSG_DONTWAIT), 0);
        }
    }
#endif

    void screenSelection() {
        QSettings preferences("klipper", "klipper");
        QVERIFY(preferences.fileName().startsWith(directory.path() + "/"));
        auto c = config;
        QVERIFY(loadPreferences(c).remember_screen);
        EngineWorker worker(paths);
        EngineState state;
        connect(&worker, &EngineWorker::stateChanged, this, [&](EngineState next) { state = next; });
        worker.initializeEngine(c);
        QVERIFY(state.pipeWire && !state.hasSelection);
        QVERIFY(fake::suppliedToken.empty());
        fake::ready = true;
        QTRY_VERIFY(state.ready);
        QVERIFY(!state.hasSelection);
        fake::portalToken = "first";
        QTRY_VERIFY(state.hasSelection);
        QCOMPARE(loadRestoreToken(), "first");
        const auto exposed = QFile::ReadGroup | QFile::WriteGroup | QFile::ReadOther | QFile::WriteOther;
        QVERIFY(!(QFile::permissions(preferences.fileName()) & exposed));
        // Reconfiguration checks the source again even before the next timer tick.
        fake::portalToken = "second";
        worker.initializeEngine(c, true);
        QCOMPARE(fake::suppliedToken, "second");
        QVERIFY(loadRestoreToken().empty());
        QVERIFY(!state.hasSelection);
        fake::portalToken = "third";
        QTRY_COMPARE(loadRestoreToken(), std::string("third"));
        QVERIFY(savePreferences(c));
        QCOMPARE(loadRestoreToken(), "third");
        fake::portalToken = "on-close";
        worker.shutdownEngine();
        QCOMPARE(loadRestoreToken(), "on-close");

        worker.initializeEngine(c);
        QCOMPARE(fake::suppliedToken, "on-close");
        worker.initializeEngine(c, true, true);
        QVERIFY(fake::suppliedToken.empty());
        fake::portalToken = "new-selection";
        QTRY_COMPARE(loadRestoreToken(), std::string("new-selection"));
        c.remember_screen = false;
        worker.initializeEngine(c, true);
        QVERIFY(fake::suppliedToken.empty());
        QVERIFY(!loadPreferences(config).remember_screen);
        fake::portalToken = "ignore";
        worker.shutdownEngine();
        QVERIFY(loadRestoreToken().empty());
        QVERIFY(savePreferences(config));
        fake::ready = false;
    }

    void retryAndFallback() {
        EngineWorker worker(paths);
        EngineState state;
        connect(&worker, &EngineWorker::stateChanged, this, [&](EngineState next) { state = next; });
        QVERIFY(storeRestoreToken("expired"));
        worker.initializeEngine(config);
        QCOMPARE(fake::suppliedToken, "expired");
        const int before = fake::screenRequests;
        QTest::qWait(250);
        QCOMPARE(fake::screenRequests, before);
        QVERIFY(!state.ready);
        QVERIFY(loadRestoreToken().empty());
        worker.initializeEngine(config, false, true);
        QVERIFY(fake::suppliedToken.empty());
        worker.shutdownEngine();

        QVERIFY(storeRestoreToken("wayland"));
        fake::pipeWireAvailable = false;
        worker.initializeEngine(config);
        QVERIFY(!state.pipeWire);
        QVERIFY(fake::suppliedToken.empty());
        fake::portalToken = "ignored";
        worker.shutdownEngine();
        QCOMPARE(loadRestoreToken(), "wayland");
        fake::pipeWireAvailable = true;
        QVERIFY(storeRestoreToken({}));
    }

    void screenControls() {
        SettingsPopup dialog(config, {{"obs_x264", "x264 H.264 (CPU)"}});
        auto *remember = dialog.findChild<QCheckBox *>("rememberScreen");
        auto *select = dialog.findChild<QPushButton *>("selectScreen");
        auto *forget = dialog.findChild<QPushButton *>("forgetSelection");
        QVERIFY(remember && select && forget);
        QVERIFY(!remember->isVisibleTo(&dialog));
        dialog.setScreenCapture(true, false);
        QVERIFY(remember->isVisibleTo(&dialog) && remember->isChecked());
        QVERIFY(!forget->isEnabled());
        QSignalSpy spy(&dialog, &SettingsPopup::configSaved);
        select->click();
        QVERIFY(select->isChecked() && remember->isChecked());
        dialog.setScreenCapture(true, true);
        forget->click();
        QVERIFY(!remember->isChecked());
        QVERIFY(spy.isEmpty());
        dialog.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Save)->click();
        QCOMPARE(spy.size(), 1);
        QVERIFY(!spy.first().first().value<RecordingConfig>().remember_screen);
        QVERIFY(spy.first().at(1).toBool());

        SettingsPopup cancelled(config, {{"obs_x264", "x264 H.264 (CPU)"}});
        cancelled.setScreenCapture(true, true);
        QSignalSpy discarded(&cancelled, &SettingsPopup::configSaved);
        cancelled.findChild<QPushButton *>("forgetSelection")->click();
        cancelled.reject();
        QVERIFY(discarded.isEmpty());
    }

    void outputHints() {
        SettingsPopup dialog(config, {{"obs_x264", "x264 H.264 (CPU)"}});
        for (auto name : {"recordingTemplate", "replayTemplate", "seconds"}) {
            auto *field = dialog.findChild<QWidget *>(name);
            QVERIFY(field);
            auto *form = qobject_cast<QFormLayout *>(field->parentWidget()->layout());
            QVERIFY(form);
            auto *label = qobject_cast<QLabel *>(form->labelForField(field));
            QVERIFY(label && label->text().contains("ⓘ"));
            if (field->objectName() == "seconds")
                QVERIFY(label->toolTip().contains("keyframe"));
            else
                for (auto token : {"%CCYY", "%MM", "%DD", "%hh", "%mm", "%ss"})
                    QVERIFY(label->toolTip().contains(token));
        }
    }

    void filenamePreviews() {
        SettingsPopup dialog(defaultsFor({1920, 1080}), {{"obs_x264", "x264 H.264 (CPU)"}});
        auto *tabs = dialog.findChild<QTabWidget *>();
        tabs->setCurrentIndex(2);
        // Some desktop styles only expand fields that explicitly request space.
        for (auto *form : tabs->currentWidget()->findChildren<QFormLayout *>())
            form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
        dialog.show();
        for (const QString key : {"recording", "replay"}) {
            auto *preview = dialog.findChild<QLabel *>(key + "Preview");
            auto *pattern = dialog.findChild<QLineEdit *>(key + "Template");
            QVERIFY(preview && pattern);
            QVERIFY(preview->isVisible());
            QVERIFY(preview->text().endsWith(".mp4"));
            QVERIFY(!preview->text().contains('%'));
            const int textWidth = preview->fontMetrics().horizontalAdvance(preview->text());
            QTRY_VERIFY_WITH_TIMEOUT(preview->width() >= textWidth, 500);
            pattern->setText("Custom-%CCYY.mp4");
            QCOMPARE(preview->text(), previewFilename(pattern->text()));
        }
    }

    void settingsTabs() {
        auto initial = defaultsFor({2560, 1440});
        SettingsPopup dialog(initial, {{"obs_x264", "x264 H.264 (CPU)"}});
        dialog.setDevices(AudioCaptureSource::devices(false), AudioCaptureSource::devices(true));
        auto *tabs = dialog.findChild<QTabWidget *>();
        QCOMPARE(tabs->count(), 4);
        QCOMPARE(tabs->tabText(3), "Shortcuts");
        auto *buttons = dialog.findChild<QDialogButtonBox *>();
        auto *save = buttons->button(QDialogButtonBox::Save);
        QVERIFY(save->isEnabled());
        auto *mic = dialog.findChild<QComboBox *>("micDevice");
        auto *toggle = dialog.findChild<QCheckBox *>("micEnabled");
        auto *modes = dialog.findChild<QButtonGroup *>();
        QVERIFY(!mic->isEnabled());
        QVERIFY(!modes->button(2)->isEnabled());
        toggle->click();
        QVERIFY(mic->isEnabled());
        mic->setCurrentIndex(1);
        dialog.findChild<QComboBox *>("desktopDevice")->setCurrentIndex(1);
        modes->button(2)->click();
        auto *resolution = dialog.findChild<QComboBox *>("resolution");
        resolution->setCurrentIndex(resolution->findData(QSize(1280, 720)));
        auto *pattern = dialog.findChild<QLineEdit *>("replayTemplate");
        pattern->setText("../bad.mp4");
        QVERIFY(!save->isEnabled());
        pattern->setText("Klip-%ss.mp4");
        dialog.findChild<QSpinBox *>("seconds")->setValue(120);
        dialog.findChild<QLineEdit *>("recordingDirectory")->setText("~/Movies");
        QVERIFY(save->isEnabled());
        QSignalSpy spy(&dialog, &SettingsPopup::configSaved);
        save->click();
        QCOMPARE(spy.size(), 1);
        auto c = spy.first().first().value<RecordingConfig>();
        QCOMPARE(c.output_width, 1280u);
        QCOMPARE(c.output_height, 720u);
        QCOMPARE(c.replay_buffer_max_time_sec, 120);
        QCOMPARE(c.replay_template, "Klip-%ss.mp4");
        QCOMPARE(c.recording_directory, QDir::home().filePath("Movies").toStdString());
        QCOMPARE(c.track_mode, AudioTrackMode::MixedAndSeparate);
        QCOMPARE(c.microphone_device_id, "usb");
        QCOMPARE(c.desktop_audio_device_id, "speaker");
        QVERIFY(c.capture_microphone);
        SettingsPopup reset(c, {{"obs_x264", "x264 H.264 (CPU)"}});
        auto *actions = reset.findChild<QDialogButtonBox *>();
        actions->button(QDialogButtonBox::RestoreDefaults)->click();
        QVERIFY(!reset.findChild<QCheckBox *>("micEnabled")->isChecked());
        QCOMPARE(reset.findChild<QSpinBox *>("seconds")->value(), 30);
        QCOMPARE(reset.findChild<QLineEdit *>("recordingTemplate")->text(),
                 "Rekording-%CCYY-%MM-%DD %hh-%mm-%ss.mp4");
        QCOMPARE(reset.findChild<QLineEdit *>("replayTemplate")->text(),
                 "Klip-%CCYY-%MM-%DD %hh-%mm-%ss.mp4");
        QVERIFY(reset.findChild<QLineEdit *>("replayDirectory")->text().endsWith("/Klipper/Replays"));
    }

    void preferences() {
        QSettings store("klipper", "klipper");
        QVERIFY(store.fileName().startsWith(directory.path() + "/"));
        EngineWorker worker(paths);
        auto requested = config;
        requested.recording_directory = directory.filePath("Custom").toStdString();
        requested.replay_buffer_directory = directory.filePath("Custom/Replays").toStdString();
        requested.recording_template = "Movie %hh-%mm.mp4";
        requested.replay_template = "Klip %ss.mp4";
        requested.capture_microphone = true;
        requested.microphone_device_id = "test mic";
        requested.track_mode = AudioTrackMode::MixedAndSeparate;
        requested.replay_buffer_max_time_sec = 76;
        requested.audio_bitrate_kbps = 192;
        requested.output_width = 1280;
        requested.output_height = 720;
        worker.initializeEngine(requested, true);
        QVERIFY(QDir(directory.filePath("Custom/Replays")).exists());
        const auto loaded = loadPreferences(config);
        QCOMPARE(loaded.recording_directory, requested.recording_directory);
        QCOMPARE(loaded.replay_buffer_directory, requested.replay_buffer_directory);
        QCOMPARE(loaded.recording_template, requested.recording_template);
        QCOMPARE(loaded.replay_template, requested.replay_template);
        QCOMPARE(loaded.track_mode, requested.track_mode);
        QCOMPARE(loaded.microphone_device_id, requested.microphone_device_id);
        QCOMPARE(loaded.audio_bitrate_kbps, 192);
        QCOMPARE(loaded.output_height, 720u);
        auto unwritable = requested;
        QTemporaryFile existingFile;
        QVERIFY(existingFile.open());
        unwritable.recording_directory = existingFile.fileName().toStdString();
        worker.initializeEngine(unwritable, true);
        QCOMPARE(loadPreferences(config).recording_directory, requested.recording_directory);
        auto bad = requested;
        bad.video_encoder_id = "invalid";
        bad.replay_buffer_max_time_sec = 1;
        worker.initializeEngine(bad, true);
        QCOMPARE(loadPreferences(config).replay_buffer_max_time_sec, 76);
        store.setValue("Replay/seconds", -5);
        store.setValue("Recording/template", "../../bad.mp4");
        QCOMPARE(loadPreferences(config).recording_template, config.recording_template);
        QCOMPARE(loadPreferences(config).replay_buffer_max_time_sec, 30);
        worker.shutdownEngine();
    }

    void audioRoutingAndOutput() {
        auto c = config;
        c.capture_desktop_audio = c.capture_microphone = true;
        RecordingEngine engine(paths);
        const auto check = [&](AudioTrackMode mode, std::vector<unsigned> masks, unsigned count) {
            fake::mixers.clear();
            fake::attached.clear();
            fake::mixerMasks.clear();
            c.track_mode = mode;
            QVERIFY(engine.initialize(c));
            QCOMPARE(fake::mixerMasks, masks);
            QCOMPARE(fake::mixers.size(), count);
            QCOMPARE(fake::attached.size(), 2 * count);
            for (unsigned i = 0; i < count; ++i) {
                QCOMPARE(fake::mixers[i], i);
                QCOMPARE(fake::attached[i], i);
                QCOMPARE(fake::attached[i + count], i);
            }
            engine.shutdown();
            QCOMPARE(fake::live, 0);
        };
        check(AudioTrackMode::Single, {1, 1}, 1);
        check(AudioTrackMode::Separate, {1, 2}, 2);
        check(AudioTrackMode::MixedAndSeparate, {3, 5}, 3);
        c.capture_desktop_audio = false;
        check(AudioTrackMode::MixedAndSeparate, {1}, 1);
        c.capture_microphone = false;
        QCOMPARE(audioRouting(c).tracks, 0u);
        check(AudioTrackMode::MixedAndSeparate, {}, 1);
        c.replay_buffer_max_time_sec = 600;
        QVERIFY(replayLimitMB(c) > 750);
        QVERIFY(!validTemplate("test.mkv"));
        QVERIFY(!validTemplate("test-%bad.mp4"));
        QVERIFY(!previewFilename("Klip-%CCYY-%MM-%DD %hh-%mm-%ss.mp4").contains('%'));
        QCOMPARE(defaultsFor({1280, 720}).output_width, 1280u);
        QVERIFY(resolutions({3440, 1440}).contains(QSize(2580, 1080)));
        for (auto size : resolutions({1365, 767})) {
            QVERIFY(size.width() <= 1365 && size.height() <= 767);
            QVERIFY(!(size.width() % 2 || size.height() % 2));
        }
    }

    void settings() {
        for (bool enabled : {false, true}) {
            config.capture_microphone = enabled;
            SettingsPopup dialog(config, {{"other", "Other"}, {"obs_x264", "x264 H.264 (CPU)"}});
            QSignalSpy spy(&dialog, &SettingsPopup::configSaved);
            if (!enabled)
                dialog.findChild<QSpinBox *>("fps")->setValue(30);
            dialog.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Save)->click();
            QCOMPARE(spy.size(), 1);
            auto result = spy.first().first().value<RecordingConfig>();
            QCOMPARE(result.capture_microphone, enabled);
            QCOMPARE(result.video_encoder_id, config.video_encoder_id);
            QCOMPARE(result.fps_num, enabled ? 60u : 30u);
        }
        SettingsPopup dialog(config, {});
        QSignalSpy spy(&dialog, &SettingsPopup::configSaved);
        dialog.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Cancel)->click();
        QVERIFY(spy.isEmpty());
        QCOMPARE(dialog.result(), int(QDialog::Rejected));
    }

    void encoderChoices() {
        fake::registered = {"obs_x264",           "ffmpeg_vaapi",
                            "ffmpeg_svt_av1",     "ffmpeg_aom_av1",
                            "ffmpeg_vaapi_tex",   "hevc_ffmpeg_vaapi",
                            "obs_nvenc_h264_tex", "ffmpeg_hevc_nvenc",
                            "av1_ffmpeg_vaapi",   "unknown"};
        EngineWorker worker(paths);
        EncoderChoices choices;
        connect(&worker, &EngineWorker::configured, this,
                [&](RecordingConfig, EncoderChoices available) { choices = available; });
        worker.initializeEngine(config);
        QCOMPARE(choices.size(), 6);
        QCOMPARE(choices[0].id, "auto");
        QCOMPARE(choices[1].id, "obs_nvenc_h264_tex");
        QCOMPARE(choices[1].label, "NVENC H.264 (GPU)");
        QCOMPARE(choices[2].id, "ffmpeg_vaapi_tex");
        QCOMPARE(choices[3].id, "hevc_ffmpeg_vaapi");
        QCOMPARE(choices[4].id, "obs_x264");
        QCOMPARE(choices[5].id, "ffmpeg_svt_av1");

        SettingsPopup dialog(config, choices);
        QSignalSpy spy(&dialog, &SettingsPopup::configSaved);
        for (auto *combo : dialog.findChildren<QComboBox *>()) {
            if (combo->objectName() != "videoEncoder")
                continue;
            QCOMPARE(combo->currentText(), "x264 H.264 (CPU)");
            combo->setCurrentIndex(2);
            QCOMPARE(combo->currentText(), "VA-API H.264 (GPU)");
        }
        dialog.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Save)->click();
        QCOMPARE(spy.size(), 1);
        QCOMPARE(spy.first().first().value<RecordingConfig>().video_encoder_id, "ffmpeg_vaapi_tex");
        worker.shutdownEngine();

        RecordingConfig automatic = config;
        automatic.video_encoder_id = "auto";
        fake::attempted.clear();
        worker.initializeEngine(automatic);
        QCOMPARE(fake::attempted.size(), 1u);
        QCOMPARE(fake::attempted.front(), "obs_nvenc_h264_tex");
        worker.shutdownEngine();
        fake::attempted.clear();
        fake::rejectHardware = true;
        worker.initializeEngine(automatic);
        QCOMPARE(fake::attempted.size(), 3u);
        QCOMPARE(fake::attempted.back(), "obs_x264");
        worker.shutdownEngine();
        QCOMPARE(fake::live, 0);
        fake::registered = {"ffmpeg_svt_av1"};
        worker.initializeEngine(config);
        QCOMPARE(choices.size(), 1);
        QCOMPARE(choices.front().id, "ffmpeg_svt_av1");
        worker.shutdownEngine();
        fake::registered.clear();
        fake::rejectHardware = false;
    }

    void retryAfterFailure() {
        using F = fake::Failure;
        RecordingEngine engine(paths);
        for (auto failure : {F::Video, F::Audio, F::Screen, F::Encoder, F::File, F::Replay}) {
            fake::failure = failure;
            QVERIFY(!engine.initialize(config));
            QCOMPARE(fake::live, 0);
            fake::failure = F::None;
            QVERIFY(engine.initialize(config));
            engine.shutdown();
            engine.shutdown();
            QCOMPARE(fake::live, 0);
        }
    }

    void worker() {
        EngineWorker worker(paths);
        EngineState state;
        connect(&worker, &EngineWorker::stateChanged, this, [&](EngineState next) { state = next; });
        config.capture_microphone = true;
        config.microphone_device_id = "mic";
        config.desktop_audio_device_id = "speaker";
        worker.initializeEngine(config);
        QCOMPARE(fake::microphone, "mic");
        QCOMPARE(fake::desktop, "speaker");
        QVERIFY(state.initialized && !state.ready);
        worker.execute(Command::StartRecording);
        QCOMPARE(fake::starts, 0);
        fake::ready = true;
        QTRY_VERIFY(state.ready);
        worker.execute(Command::StartRecording);
        worker.execute(Command::StartRecording);
        worker.execute(Command::StartReplay);
        QCOMPARE(fake::starts, 2);
        worker.initializeEngine(config);
        QVERIFY(state.replay && state.recording);
        worker.execute(Command::StopRecording);
        QVERIFY(state.stoppingRecording);
        fake::stopped(false, 0);
        QTRY_VERIFY(!state.recording);
        QVERIFY(state.replay);

        for (int i = 1; i <= 2; ++i) {
            QTemporaryFile clip;
            QVERIFY(clip.open());
            worker.execute(Command::Save);
            worker.execute(Command::Save);
            QCOMPARE(fake::saves, i);
            QVERIFY(state.saving && state.message.isEmpty());
            fake::saved(clip.fileName().toStdString());
            QTRY_VERIFY(!state.saving);
            QVERIFY(state.message.contains(clip.fileName()));
        }
        worker.execute(Command::Save);
        fake::saved(directory.filePath("missing.mp4").toStdString());
        QTRY_VERIFY(!state.saving);
        QVERIFY(state.message.contains("unavailable"));
        worker.execute(Command::Save);
        fake::stopped(true, OBS_OUTPUT_NO_SPACE);
        QTRY_VERIFY(!state.busy());
        QVERIFY(state.message.contains("disk"));
        auto bad = config;
        bad.video_encoder_id = "invalid";
        worker.initializeEngine(bad);
        QVERIFY(state.ready && state.message.contains("restored"));
        worker.shutdownEngine();
        QCOMPARE(fake::live, 0);
    }
};
QTEST_MAIN(Regression)
#include "regression.moc"
