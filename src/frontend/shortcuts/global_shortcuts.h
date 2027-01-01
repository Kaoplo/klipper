// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "desktop_launcher.h"
#include <QDBusConnection>
#include <QDBusMessage>
#include <QMap>
#include <QObject>
#include <QSet>
#include <QTimer>
#include <functional>

namespace klipper {
inline constexpr char desktopId[] = "hu.pawz.klipper";

struct Shortcut {
    const char *id;
    const char *description;
    const char *keys;
};
inline constexpr Shortcut shortcutActions[] = {
    {"toggle-recording", "Start / stop recording", "Alt+F9"},
    {"save-clip", "Save instant replay", "Alt+F10"},
    {"toggle-replay", "Turn instant replay on / off", "Alt+Shift+F10"},
};

// The desktop owns the assignments. Only active bindings suppress local shortcuts.
class GlobalShortcuts : public QObject {
    Q_OBJECT
public:
    explicit GlobalShortcuts(QObject *parent = nullptr);
    ~GlobalShortcuts() override;
    void start();
    void configure();
    void installLauncher();
    bool needsLauncher() const { return launcherAction_ != launcher::Action::None; }
    bool updatingLauncher() const { return launcherAction_ == launcher::Action::Update; }
    QString binding(const QString &id) const { return bindings_.value(id); }
    QString status() const { return status_; }
    bool canConfigure() const { return !session_.isEmpty() && version_ >= 2 && request_.isEmpty(); }
    bool pending() const { return timeout_.isActive(); }

signals:
    void activated(QString id);
    void changed();

private slots:
    void response(const QDBusMessage &message);
    void sessionClosed(const QDBusMessage &message);
    void shortcutEvent(const QDBusMessage &message);

private:
    void checkVersion();
    void closeSession();
    void fail(const QString &reason);
    void request(const QString &method, QVariantList arguments, QVariantMap options = {});
    void updateBindings(const QVariant &shortcuts);
    void call(const QString &interface, const QString &method, const QVariantList &args,
              std::function<void(const QDBusMessage &)> done);

    QDBusConnection bus_;
    QTimer timeout_;
    QString session_, request_, status_;
    QMap<QString, QString> bindings_;
    QSet<QString> held_;
    launcher::Action launcherAction_ = launcher::Action::None;
    bool registered_ = false;
    uint version_ = 0;
    int generation_ = 0;
};
} // namespace klipper
