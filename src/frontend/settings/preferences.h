#pragma once
#include "recording_engine/config/recording_config.h"
#include <QList>
#include <QSize>
#include <QString>
#include <QVariantMap>

namespace klipper {
QList<QSize> resolutions(QSize native);
RecordingConfig defaultsFor(QSize native);
std::string loadRestoreToken();
bool storeRestoreToken(const std::string &token);
RecordingConfig loadPreferences(const RecordingConfig &defaults);
QVariantMap preferenceValues(const RecordingConfig &config);
bool savePreferences(const RecordingConfig &config);
QString expandDirectory(QString path);
bool validTemplate(const QString &name);
QString previewFilename(QString name);
} // namespace klipper
