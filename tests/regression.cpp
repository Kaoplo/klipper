#include <QtTest>
#include "fake_obs.h"
#include "frontend/engine_worker.h"
#include "frontend/settings_window.h"
#include <QPushButton>
#include <QSpinBox>

using namespace klipper;

class Regression : public QObject {
    Q_OBJECT
    QTemporaryDir directory;
    RecordingConfig config;
private slots:
    void initTestCase() {
        QVERIFY(directory.isValid());
        config.plugin_bin_dir = directory.path().toStdString();
        config.replay_buffer_directory = config.plugin_bin_dir;
        config.output_path = directory.filePath("test.mp4").toStdString();
    }

    void settings() {
        for (bool enabled : {false, true}) {
            config.capture_microphone = enabled;
            SettingsPopup dialog(config, {"other", "obs_x264"});
            QSignalSpy spy(&dialog, &SettingsPopup::configSaved);
            if (!enabled)
                dialog.findChild<QSpinBox *>()->setValue(30);
            for (auto *button : dialog.findChildren<QPushButton *>())
                if (button->text().startsWith("Save"))
                    button->click();
            QCOMPARE(spy.size(), 1);
            auto result = spy.first().first().value<RecordingConfig>();
            QCOMPARE(result.capture_microphone, enabled);
            QCOMPARE(result.video_encoder_id, config.video_encoder_id);
            QCOMPARE(result.fps_num, enabled ? 60u : 30u);
        }
        SettingsPopup dialog(config, {});
        QSignalSpy spy(&dialog, &SettingsPopup::configSaved);
        for (auto *button : dialog.findChildren<QPushButton *>())
            button->click();
        QVERIFY(spy.isEmpty());
        QCOMPARE(dialog.result(), int(QDialog::Rejected));
    }

    void retryAfterFailure() {
        using F = fake::Failure;
        RecordingEngine engine;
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
        EngineWorker worker;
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
