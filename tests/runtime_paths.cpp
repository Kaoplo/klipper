// SPDX-FileCopyrightText: 2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "recording_engine/core/runtime_paths.h"
#include "recording_engine/output/video_only.h"

#include <QtTest>
#include <fstream>

using klipper::RuntimePaths;
namespace fs = std::filesystem;

namespace {
void write(const fs::path &file, const char *content = "") {
    fs::create_directories(file.parent_path());
    std::ofstream(file) << content;
}

void makeBundle(const fs::path &prefix) {
    for (const auto *name : {"obs-ffmpeg-mux", "obs-nvenc-test", "ffmpeg"}) {
        const auto exe = prefix / "bin" / name;
        write(exe, "#!/bin/sh\nexit 1\n");
        fs::permissions(exe, fs::perms::owner_exec, fs::perm_options::add);
    }
    write(prefix / "lib/libobs.so.30");
    fs::create_symlink("libobs.so.30", prefix / "lib/libobs.so");
    write(prefix / "lib/libobs-opengl.so");
    write(prefix / "share/obs/libobs/default.effect");
    write(prefix / "share/obs/libobs/format_conversion.effect");
    for (const auto &name : RuntimePaths::modules) {
        write(prefix / "lib/obs-modules/core" / (name + ".so"));
        write(prefix / "share/obs/obs-modules/core" / name / "locale/en-US.ini");
    }
}
} // namespace

class RuntimePathTests : public QObject {
    Q_OBJECT
private slots:
    void nativeLayouts() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const fs::path root(dir.path().toStdString());
        auto paths = RuntimePaths::native(root);
        QVERIFY(paths.pluginDirectory == root / "lib/obs-plugins");
        QVERIFY(paths.pluginData == root / "share/obs/obs-plugins");
        QCOMPARE(paths.graphicsModule, "libobs-opengl");
        write(root / "lib/obs-modules/core/obs-ffmpeg.so");
        paths = RuntimePaths::native(root);
        QVERIFY(paths.pluginDirectory == root / "lib/obs-modules/core");
        QVERIFY(paths.pluginData == root / "share/obs/obs-modules/core");
        QVERIFY(paths.validationError().empty());
    }

    void portableLayout() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const fs::path root(dir.path().toStdString());
        const auto prefix = root / "Moved AppDir/usr";
        makeBundle(root / "original/usr");
        fs::rename(root / "original", root / "Moved AppDir");
        const auto paths = RuntimePaths::portable(prefix / "bin/klipper-gui");
        QVERIFY(paths.validationError().empty());
        QVERIFY(paths.pluginDirectory == prefix / "lib/obs-modules/core");
        QVERIFY(paths.pluginData == prefix / "share/obs/obs-modules/core");
        QCOMPARE(paths.graphicsModule, (prefix / "lib/libobs-opengl.so").string());
        QCOMPARE(paths.ffmpeg, (prefix / "bin/ffmpeg").string());
        QVERIFY_EXCEPTION_THROWN(RuntimePaths::portable("bin/klipper-gui"), std::invalid_argument);

        // A missing file must never select a legacy module or a program on PATH.
        write(prefix / "lib/obs-plugins/obs-ffmpeg.so");
        for (const auto *relative : {"lib/obs-modules/core/obs-ffmpeg.so", "bin/ffmpeg",
                                     "bin/obs-ffmpeg-mux", "bin/obs-nvenc-test", "lib/libobs-opengl.so",
                                     "share/obs/libobs/default.effect", "share/obs/obs-modules/core/obs-x264/locale/en-US.ini"}) {
            const auto file = prefix / relative;
            fs::rename(file, root / "removed");
            QVERIFY(paths.validationError().find(relative) != std::string::npos);
            fs::rename(root / "removed", file);
        }
        fs::rename(prefix / "lib/libobs.so.30", root / "external");
        fs::create_symlink(root / "external", prefix / "lib/libobs.so.30");
        QVERIFY(paths.validationError().find("libobs.so") != std::string::npos);
    }

    void videoOnlyUsesSelectedProgram() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const fs::path root(dir.path().toStdString());
        makeBundle(root);
        const auto paths = RuntimePaths::portable(root / "bin/klipper-gui");
        const auto video = root / "saved replay.mp4";
        write(video, "original");
        write(paths.ffmpeg, "#!/bin/sh\nfor output do :; done\nprintf processed > \"$output\"\n");
        QVERIFY(klipper::finalizeVideoOnly(video.string(), paths.ffmpeg));
        std::string content;
        std::ifstream(video) >> content;
        QCOMPARE(content, "processed");
        fs::permissions(paths.ffmpeg, fs::perms::owner_read);
        QVERIFY(paths.validationError().find("bin/ffmpeg") != std::string::npos);
        QVERIFY(!klipper::finalizeVideoOnly(video.string(), paths.ffmpeg));
    }
};

QTEST_GUILESS_MAIN(RuntimePathTests)
#include "runtime_paths.moc"
