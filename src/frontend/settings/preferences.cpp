// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "preferences.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QStandardPaths>
#include <QRegularExpression>

namespace klipper {
QList<QSize> resolutions(QSize native) {
    QList<QSize> sizes;
    if (native.isEmpty())
        return sizes;
    auto add = [&](int height) {
        int width = 2 * qRound(double(native.width()) * height / native.height() / 2);
        sizes.append({qMin(width, native.width() & ~1), height});
    };
    add(native.height() & ~1);
    for (int height : {2160, 1440, 1080, 900, 720, 540, 480})
        if (height < sizes.first().height())
            add(height);
    return sizes;
}

RecordingConfig defaultsFor(QSize native) {
    RecordingConfig c;
    c.base_width = native.width();
    c.base_height = native.height();
    for (const auto &size : resolutions(native)) {
        if (size.height() <= 1080) {
            c.output_width = size.width();
            c.output_height = size.height();
            break;
        }
    }
    auto videos = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    if (videos.isEmpty())
        videos = QDir::home().filePath("Videos");
    QDir dir(QDir(videos).filePath("Klipper"));
    c.recording_directory = dir.path().toStdString();
    c.replay_buffer_directory = dir.filePath("Replays").toStdString();
    return c;
}

QString expandDirectory(QString path) {
    path = path.trimmed();
    if (path == "~" || path.startsWith("~/"))
        path.replace(0, 1, QDir::homePath());
    return path.isEmpty() ? path : QDir::cleanPath(path);
}

bool validTemplate(const QString &name) {
    static const QRegularExpression allowed(R"(\A(?:[^%/\\\x00-\x1f]|%(?:CCYY|MM|DD|hh|mm|ss))+\.mp4\z)");
    return allowed.match(name).hasMatch() && name.trimmed() == name && name.toUtf8().size() <= 240;
}

QString previewFilename(QString name) {
    const auto now = QDateTime::currentDateTime();
    for (auto part : {"CCYY", "MM", "DD", "hh", "mm", "ss"}) {
        QString token(part);
        auto format = token == "CCYY" ? "yyyy" : token == "DD" ? "dd" : token;
        name.replace("%" + token, now.toString(format));
    }
    return name;
}

// Only the capture worker handles the opaque single-use token. Never copy it
// into the settings dialog or include it in a normal preferences write.
static constexpr auto tokenKey = "Capture/restoreToken";
static bool restrictAccess(const QString &path) {
    return !QFile::exists(path) ||
           QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
}

std::string loadRestoreToken() {
    QSettings settings("klipper", "klipper");
    settings.setFallbacksEnabled(false);
    if (!settings.contains(tokenKey) || !restrictAccess(settings.fileName()))
        return {};
    return settings.value(tokenKey).toString().toStdString();
}

bool storeRestoreToken(const std::string &token) {
    QSettings settings("klipper", "klipper");
    settings.setFallbacksEnabled(false);
    if (token.empty())
        settings.remove(tokenKey);
    else {
        if (!restrictAccess(settings.fileName()))
            return false;
        settings.setValue(tokenKey, QString::fromStdString(token));
    }
    settings.sync();
    return settings.status() == QSettings::NoError && restrictAccess(settings.fileName());
}

RecordingConfig loadPreferences(const RecordingConfig &defaults) {
    QSettings s("klipper", "klipper");
    auto c = defaults;
    auto text = [&](const char *key, std::string &value) {
        auto stored = s.value(key).toString();
        if (!stored.isEmpty())
            value = stored.toStdString();
    };
    auto number = [&](const char *key, int min, int max, int fallback) {
        bool ok;
        int n = s.value(key).toInt(&ok);
        return ok && n >= min && n <= max ? n : fallback;
    };
    const auto size = s.value("Video/resolution").toSize();
    if (resolutions({int(c.base_width), int(c.base_height)}).contains(size)) {
        c.output_width = size.width();
        c.output_height = size.height();
    }
    c.remember_screen = s.value("Capture/rememberScreen", true).toBool();
    c.fps_num = number("Video/fps", 10, 240, c.fps_num);
    c.video_bitrate_kbps = number("Video/bitrate", 100, 100000, c.video_bitrate_kbps);
    text("Video/encoder", c.video_encoder_id);
    c.capture_desktop_audio = s.value("Audio/desktop", c.capture_desktop_audio).toBool();
    // Only opt into microphone capture on an explicit saved choice.
    c.capture_microphone = s.value("Audio/microphone", false).toString() == "true";
    text("Audio/desktopDevice", c.desktop_audio_device_id);
    text("Audio/microphoneDevice", c.microphone_device_id);
    c.track_mode = AudioTrackMode(number("Audio/tracks", 0, 2, 0));
    c.audio_bitrate_kbps = number("Audio/bitrate", 64, 320, 128);
    c.replay_buffer_max_time_sec = number("Replay/seconds", 1, 3600, 30);
    auto output = [&](QString group, std::string &dir, std::string &name) {
        auto path = expandDirectory(s.value(group + "/directory").toString());
        auto pattern = s.value(group + "/template").toString();
        if (QDir::isAbsolutePath(path))
            dir = path.toStdString();
        if (validTemplate(pattern))
            name = pattern.toStdString();
    };
    output("Recording", c.recording_directory, c.recording_template);
    output("Replay", c.replay_buffer_directory, c.replay_template);
    return c;
}

QVariantMap preferenceValues(const RecordingConfig &c) {
    return {
        {"Capture/rememberScreen", c.remember_screen},
        {"Video/resolution", QSize(c.output_width, c.output_height)},
        {"Video/fps", c.fps_num},
        {"Video/bitrate", c.video_bitrate_kbps},
        {"Video/encoder", QString::fromStdString(c.video_encoder_id)},
        {"Audio/desktop", c.capture_desktop_audio},
        {"Audio/microphone", c.capture_microphone},
        {"Audio/desktopDevice", QString::fromStdString(c.desktop_audio_device_id)},
        {"Audio/microphoneDevice", QString::fromStdString(c.microphone_device_id)},
        {"Audio/tracks", int(c.track_mode)},
        {"Audio/bitrate", c.audio_bitrate_kbps},
        {"Recording/directory", QString::fromStdString(c.recording_directory)},
        {"Recording/template", QString::fromStdString(c.recording_template)},
        {"Replay/directory", QString::fromStdString(c.replay_buffer_directory)},
        {"Replay/template", QString::fromStdString(c.replay_template)},
        {"Replay/seconds", c.replay_buffer_max_time_sec},
    };
}

bool savePreferences(const RecordingConfig &c) {
    QSettings s("klipper", "klipper");
    if (!c.remember_screen)
        s.remove(tokenKey);
    const auto values = preferenceValues(c);
    for (auto it = values.cbegin(); it != values.cend(); ++it)
        s.setValue(it.key(), it.value());
    s.sync();
    return s.status() == QSettings::NoError;
}
} // namespace klipper
