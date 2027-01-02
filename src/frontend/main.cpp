// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "frontend/main_window.h"
#include "frontend/shortcuts/global_shortcuts.h"
#include "build_info.h"

#include <QApplication>
#include <QMessageBox>
#include <iostream>
#include <stdexcept>

#if defined(KLIPPER_WAYLAND_CLIENT) && defined(ENABLE_WAYLAND)
#include <obs/obs-nix-platform.h>
#endif

#ifdef KLIPPER_PORTABLE
#include "recording_engine/core/obs_context.h"
#include <obs/obs.h>
#include <string_view>

static bool checkObs(const klipper::RuntimePaths &paths) {
    klipper::RecordingConfig config;
    config.base_width = config.output_width = 640;
    config.base_height = config.output_height = 360;
    klipper::ObsContext context;
    if (!context.initialize(config, paths))
        return false;

    const auto registered = [](auto enumerate, std::string_view expected) {
        const char *id = nullptr;
        for (size_t i = 0; enumerate(i, &id); ++i)
            if (expected == id)
                return true;
        std::cerr << "Missing OBS capability: " << expected << '\n';
        return false;
    };
    return registered(obs_enum_encoder_types, "obs_x264") &&
           registered(obs_enum_encoder_types, "ffmpeg_aac") &&
           registered(obs_enum_output_types, "ffmpeg_muxer") &&
           registered(obs_enum_output_types, "replay_buffer") &&
           registered(obs_enum_input_types, "pulse_output_capture") &&
           registered(obs_enum_input_types, "pulse_input_capture") &&
           registered(obs_enum_input_types, QGuiApplication::platformName().startsWith("wayland")
                                                ? "pipewire-screen-capture-source"
                                                : "xshm_input");
}
#endif

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QGuiApplication::setDesktopFileName(klipper::desktopId);
    QCoreApplication::setOrganizationDomain("pawz.hu");
    QCoreApplication::setApplicationName("klipper");
    QCoreApplication::setApplicationVersion(QString::fromUtf8(klipper::build::version));
    std::cout << klipper::build::summary << '\n' << klipper::build::details << std::endl;

#ifdef KLIPPER_PORTABLE
    const bool runtimeCheck = app.arguments().contains("--check-runtime");
    const bool obsCheck = app.arguments().contains("--check-obs");
#endif
    klipper::RuntimePaths paths;
    try {
#ifdef KLIPPER_PORTABLE
        paths = klipper::RuntimePaths::portable(QCoreApplication::applicationFilePath().toStdString());
        if (const auto error = paths.validationError(); !error.empty())
            throw std::runtime_error(error);
        paths.verifyLoadedObs();
#else
        paths = klipper::RuntimePaths::native();
#endif
    } catch (const std::exception &error) {
        std::cerr << "Klipper runtime error: " << error.what() << '\n';
#ifdef KLIPPER_PORTABLE
        if (runtimeCheck || obsCheck)
            return 1;
#endif
        QMessageBox::critical(nullptr, "Klipper runtime error", QString::fromUtf8(error.what()));
        return 1;
    }

#if defined(KLIPPER_WAYLAND_CLIENT) && defined(ENABLE_WAYLAND)
    if (app.platformName().startsWith("wayland"))
        obs_set_nix_platform(OBS_NIX_PLATFORM_WAYLAND);
#endif

#ifdef KLIPPER_PORTABLE
    if (runtimeCheck)
        return 0;
    if (obsCheck)
        return checkObs(paths) ? 0 : 1;
#endif
    klipper::MainWindow window(paths);
    window.show();

    return app.exec();
}
