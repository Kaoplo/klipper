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

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QGuiApplication::setDesktopFileName(klipper::desktopId);
    QCoreApplication::setOrganizationDomain("pawz.hu");
    QCoreApplication::setApplicationName("klipper");
    QCoreApplication::setApplicationVersion(QString::fromUtf8(klipper::build::version));
    std::cout << klipper::build::summary << '\n'
              << klipper::build::details << std::endl;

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
        QMessageBox::critical(nullptr, "Klipper runtime error", QString::fromUtf8(error.what()));
        return 1;
    }

#if defined(KLIPPER_WAYLAND_CLIENT) && defined(ENABLE_WAYLAND)
    if (app.platformName().startsWith("wayland"))
        obs_set_nix_platform(OBS_NIX_PLATFORM_WAYLAND);
#endif

    klipper::MainWindow window(paths);
    window.show();

    return app.exec();
}
