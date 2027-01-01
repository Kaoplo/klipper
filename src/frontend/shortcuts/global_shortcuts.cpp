// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "global_shortcuts.h"
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusServiceWatcher>
#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <QUuid>

namespace klipper {
namespace {
const QString launcher = QString(desktopId) + ".desktop";
constexpr auto service = "org.freedesktop.portal.Desktop";
constexpr auto path = "/org/freedesktop/portal/desktop";
constexpr auto portal = "org.freedesktop.portal.GlobalShortcuts";
constexpr auto requestInterface = "org.freedesktop.portal.Request";
constexpr auto sessionInterface = "org.freedesktop.portal.Session";
using Bindings = QList<std::pair<QString, QVariantMap>>;

QString token() {
    return "klipper_" + QUuid::createUuid().toString(QUuid::Id128);
}
QDBusMessage methodCall(const QString &object, const QString &interface, const QString &method) {
    return QDBusMessage::createMethodCall(service, object, interface, method);
}
} // namespace

GlobalShortcuts::GlobalShortcuts(QObject *parent)
    : QObject(parent), bus_(QDBusConnection::connectToBus(QDBusConnection::SessionBus, token())) {
    qDBusRegisterMetaType<Bindings::value_type>();
    qDBusRegisterMetaType<Bindings>();
    timeout_.setSingleShot(true);
    connect(&timeout_, &QTimer::timeout, this, [this] { fail("The desktop did not respond."); });
    auto *watcher = new QDBusServiceWatcher(service, bus_, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &previous, const QString &owner) {
                if (!previous.isEmpty())
                    registered_ = false;
                if (owner.isEmpty())
                    fail("The desktop portal stopped.");
                else if (!pending())
                    start();
            });
    bus_.connect(service, {}, requestInterface, "Response", this, SLOT(response(QDBusMessage)));
    bus_.connect(service, {}, sessionInterface, "Closed", this, SLOT(sessionClosed(QDBusMessage)));
    for (auto event : {"Activated", "Deactivated", "ShortcutsChanged"})
        bus_.connect(service, path, portal, event, this, SLOT(shortcutEvent(QDBusMessage)));
}

GlobalShortcuts::~GlobalShortcuts() {
    closeSession();
    QDBusConnection::disconnectFromBus(bus_.name());
}

void GlobalShortcuts::closeSession() {
    ++generation_;
    timeout_.stop();
    if (!request_.isEmpty())
        bus_.send(methodCall(request_, requestInterface, "Close"));
    if (!session_.isEmpty())
        bus_.send(methodCall(session_, sessionInterface, "Close"));
    request_.clear();
    session_.clear();
    held_.clear();
    bindings_.clear();
}

void GlobalShortcuts::fail(const QString &reason) {
    closeSession();
    status_ = "Global shortcuts unavailable. " + reason;
    emit changed();
}

void GlobalShortcuts::call(const QString &interface, const QString &method, const QVariantList &args,
                           std::function<void(const QDBusMessage &)> done) {
    auto message = methodCall(path, interface, method);
    message.setArguments(args);
    auto *watcher = new QDBusPendingCallWatcher(bus_.asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this, watcher, done, generation = generation_] {
                watcher->deleteLater();
                if (generation == generation_)
                    done(watcher->reply());
            });
}

void GlobalShortcuts::start() {
    if (pending())
        return;
    closeSession();
    if (!bus_.isConnected()) {
        fail("No desktop session bus is available.");
        return;
    }
    needsLauncher_ = false;
    status_ = "Checking desktop support…";
    timeout_.start(30000);
    emit changed();
    if (registered_) {
        checkVersion();
        return;
    }
    // Register the dedicated connection before any portal call. Older portals
    // and sandboxed installations may determine application identity themselves.
    call("org.freedesktop.host.portal.Registry", "Register", {desktopId, QVariantMap{}},
         [this](const QDBusMessage &reply) {
             registered_ = reply.type() == QDBusMessage::ReplyMessage;
             if (reply.errorName() == "org.freedesktop.portal.Error.Failed" &&
                 QStandardPaths::locate(QStandardPaths::ApplicationsLocation, launcher).isEmpty()) {
                 needsLauncher_ = true;
                 fail("The desktop could not identify Klipper.");
                 return;
             }
             checkVersion();
         });
}

void GlobalShortcuts::installLauncher() {
    if (!needsLauncher_ || pending())
        return;
    const QDir dir(QStandardPaths::writableLocation(QStandardPaths::ApplicationsLocation));
    QFile source(":/" + launcher);
    QTemporaryFile file(dir.filePath(".klipper-XXXXXX"));
    if (!dir.mkpath(".") || !source.open(QIODevice::ReadOnly) || !file.open()) {
        fail("Could not create the desktop entry in " + dir.path());
        return;
    }
    // Quote the executable for both desktop entry string parsing and Exec parsing.
    QString executable = QCoreApplication::applicationFilePath();
    if (executable.contains('\n') || executable.contains('\r')) {
        fail("The executable path contains a line break.");
        return;
    }
    executable.replace("\\", "\\\\").replace("\"", "\\\"").replace("$", "\\$").replace("`", "\\`");
    executable.replace("\\", "\\\\").replace("%", "%%");
    auto data = source.readAll();
    data.replace("Exec=klipper-gui", "Exec=\"" + executable.toUtf8() + "\"");
    // rename() never replaces an existing launcher.
    if (file.write(data) != data.size() || !file.flush() || !file.rename(dir.filePath(launcher))) {
        needsLauncher_ = !QFile::exists(dir.filePath(launcher));
        fail("Could not install the desktop entry. " + file.errorString());
        return;
    }
    file.setAutoRemove(false);
    start();
}

void GlobalShortcuts::checkVersion() {
    call("org.freedesktop.DBus.Properties", "Get", {portal, "version"}, [this](const QDBusMessage &reply) {
        version_ = reply.arguments().value(0).value<QDBusVariant>().variant().toUInt();
        if (!version_) {
            fail("The desktop does not provide the global shortcuts portal.");
            return;
        }
        request("CreateSession", {}, {{"session_handle_token", token()}});
    });
}

void GlobalShortcuts::request(const QString &method, QVariantList args, QVariantMap options) {
    // Listen before sending. A fast portal can signal Response before the
    // method reply arrives. Match only this connection's outstanding request.
    const auto handle = token();
    options.insert("handle_token", handle);
    args.append(options);
    const auto sender = bus_.baseService().mid(1).replace('.', '_');
    request_ = QString(path) + "/request/" + sender + "/" + handle;
    timeout_.start(120000);
    call(portal, method, args, [this, method, expected = request_](const QDBusMessage &reply) {
        if (request_ != expected)
            return;
        auto returned = reply.arguments().value(0).value<QDBusObjectPath>().path();
        if (returned.isEmpty())
            fail(method + " failed. " + reply.errorMessage());
        else
            request_ = returned;
    });
}

void GlobalShortcuts::response(const QDBusMessage &message) {
    if (request_.isEmpty() || message.path() != request_)
        return;
    request_.clear();
    const auto args = message.arguments();
    const auto code = args.value(0).toUInt();
    if (code != 0) {
        fail(code == 1 ? "Shortcut approval was cancelled." : "The desktop rejected the shortcut request.");
        return;
    }
    const auto result = qdbus_cast<QVariantMap>(args.value(1));
    if (session_.isEmpty()) {
        session_ = result.value("session_handle").toString();
        if (session_.isEmpty()) {
            fail("The desktop did not return a shortcut session.");
            return;
        }
        // Bind once per session. Stable IDs let the desktop restore existing
        // assignments and present only new actions for approval.
        Bindings shortcuts;
        for (auto action : shortcutActions)
            shortcuts.append({action.id,
                              {{"description", action.description},
                               {"preferred_trigger", QString(action.keys).toUpper()}}});
        status_ = "Waiting for desktop approval…";
        request("BindShortcuts",
                {QVariant::fromValue(QDBusObjectPath(session_)), QVariant::fromValue(shortcuts), QString()});
        emit changed();
    } else {
        timeout_.stop();
        updateBindings(result.value("shortcuts"));
    }
}

void GlobalShortcuts::updateBindings(const QVariant &shortcuts) {
    bindings_.clear();
    held_.clear();
    for (const auto &[id, properties] : qdbus_cast<Bindings>(shortcuts)) {
        const auto trigger = properties.value("trigger_description").toString().trimmed();
        for (auto action : shortcutActions)
            if (id == action.id && !trigger.isEmpty())
                bindings_.insert(id, trigger);
    }
    status_ = bindings_.size() == std::size(shortcutActions) ? "Global shortcuts are active."
              : bindings_.isEmpty()                          ? "No global shortcuts are assigned."
                                                             : "Some global shortcuts are unassigned.";
    emit changed();
}

void GlobalShortcuts::shortcutEvent(const QDBusMessage &message) {
    const auto args = message.arguments();
    if (session_.isEmpty() || args.value(0).value<QDBusObjectPath>().path() != session_ || pending())
        return;
    if (message.member() == "ShortcutsChanged") {
        updateBindings(args.value(1));
        return;
    }
    const auto id = args.value(1).toString();
    if (message.member() == "Deactivated")
        held_.remove(id);
    else if (bindings_.contains(id) && !held_.contains(id)) {
        held_.insert(id);
        emit activated(id);
    }
}

void GlobalShortcuts::sessionClosed(const QDBusMessage &message) {
    if (!session_.isEmpty() && message.path() == session_) {
        session_.clear();
        fail("The desktop closed the shortcut session.");
    }
}

void GlobalShortcuts::configure() {
    if (!canConfigure())
        return;
    call(portal, "ConfigureShortcuts",
         {QVariant::fromValue(QDBusObjectPath(session_)), QString(), QVariantMap{}},
         [this](const QDBusMessage &reply) {
             if (reply.type() == QDBusMessage::ErrorMessage) {
                 version_ = 1;
                 status_ = "Use your desktop's shortcut settings to change bindings.";
                 emit changed();
             }
         });
}
} // namespace klipper
