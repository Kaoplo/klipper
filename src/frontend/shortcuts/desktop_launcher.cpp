// SPDX-FileCopyrightText: 2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "desktop_launcher.h"
#include "global_shortcuts.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTemporaryFile>

namespace klipper::launcher {
namespace {
const QString name = QString(desktopId) + ".desktop";

QString entryPath() {
    return QDir(QStandardPaths::writableLocation(QStandardPaths::ApplicationsLocation)).filePath(name);
}

QString target() {
#ifdef KLIPPER_PORTABLE
    if (qEnvironmentVariableIsSet("APPIMAGE") || qEnvironmentVariableIsSet("APPDIR")) {
        const auto image = qEnvironmentVariable("APPIMAGE");
        const QFileInfo info(image);
        if (!info.isAbsolute() || !info.isFile() || !info.isExecutable())
            return {};
        return image;
    }
#endif
    return QCoreApplication::applicationFilePath();
}

#ifdef KLIPPER_PORTABLE
QByteArray marker(const QByteArray &body) {
    return "X-Klipper-AppImage-SHA256=" + QCryptographicHash::hash(body, QCryptographicHash::Sha256).toHex() +
           '\n';
}
#endif

QByteArray render(QString executable) {
    QFile source(":/" + name);
    if (executable.isEmpty() || executable.contains('\n') || executable.contains('\r') ||
        !source.open(QIODevice::ReadOnly))
        return {};
    // Quote for both desktop entry string parsing and Exec parsing.
    executable.replace("\\", "\\\\").replace("\"", "\\\"").replace("$", "\\$").replace("`", "\\`");
    executable.replace("\\", "\\\\").replace("%", "%%");
    auto data = source.readAll();
    data.replace("Exec=klipper-gui", "Exec=\"" + executable.toUtf8() + "\"");
#ifdef KLIPPER_PORTABLE
    if (qEnvironmentVariableIsSet("APPIMAGE"))
        data += marker(data);
#endif
    return data;
}

bool installIcon() {
    QDir dir(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation));
    const QString icons = "icons/hicolor/512x512/apps";
    const auto path = dir.filePath(icons + "/" + desktopId + ".png");
    return QFileInfo(path).isFile() || (dir.mkpath(icons) && QFile::copy(":/512.png", path));
}
} // namespace

Action appImageAction() {
#ifdef KLIPPER_PORTABLE
    if (!qEnvironmentVariableIsSet("APPIMAGE"))
        return Action::None;
    const auto desired = render(target());
    if (desired.isEmpty())
        return Action::None;
    QFile entry(entryPath());
    const QFileInfo info(entry);
    if (info.isSymLink())
        return Action::None;
    if (!info.exists())
        return QStandardPaths::locate(QStandardPaths::ApplicationsLocation, name).isEmpty() ? Action::Install
                                                                                            : Action::None;
    if (!info.isFile() || info.size() > 65536 || !entry.open(QIODevice::ReadOnly))
        return Action::None;
    const auto current = entry.readAll();
    const auto pos = current.lastIndexOf("X-Klipper-AppImage-SHA256=");
    if (current != desired && pos > 0 && current.mid(pos) == marker(current.left(pos)))
        return Action::Update;
#endif
    return Action::None;
}

QString install(Action action) {
    const auto data = render(target());
    if (data.isEmpty())
        return "Cannot create a launcher without a valid persistent executable path.";
    const auto path = entryPath();
    const auto dir = QFileInfo(path).dir();
    if (!dir.mkpath(".") || !installIcon())
        return "Could not install the application icon or create the applications directory.";
    if (action == Action::Update) {
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size())
            return file.errorString();
        // Recheck after the user clicks, in case another program edited the entry.
        if (appImageAction() != Action::Update)
            return "The desktop entry changed. It was left untouched.";
        if (!file.commit())
            return file.errorString();
    } else {
        QTemporaryFile file(dir.filePath(".klipper-XXXXXX"));
        if (!file.open() || file.write(data) != data.size() || !file.flush() || !file.rename(path))
            return "Could not install the desktop entry. " + file.errorString();
        file.setAutoRemove(false);
    }
    return {};
}
} // namespace klipper::launcher
