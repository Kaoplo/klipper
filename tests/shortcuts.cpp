// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "frontend/settings/shortcut_settings.h"
#include "frontend/shortcuts/global_shortcuts.h"
#include <QDBusMetaType>
#include <QDBusVirtualObject>
#include <QLabel>
#include <QPushButton>
#include <QtTest>

namespace {
constexpr auto path = "/org/freedesktop/portal/desktop";
constexpr auto session = "/org/freedesktop/portal/desktop/session/test";
constexpr auto portal = "org.freedesktop.portal.GlobalShortcuts";
using Bindings = QList<std::pair<QString, QVariantMap>>;

class FakePortal : public QDBusVirtualObject {
public:
    uint version = 2, response = 0;
    QString identity, signature;
    QStringList triggers;
    bool configured = false;
    Bindings assigned{{"toggle-recording", {{"trigger_description", "Meta+R"}}}};

    QString introspect(const QString &) const override { return {}; }
    bool handleMessage(const QDBusMessage &m, const QDBusConnection &bus) override {
        const auto args = m.arguments();
        if (m.member() == "Register") {
            identity = args.first().toString();
            if (QStandardPaths::locate(QStandardPaths::ApplicationsLocation, identity + ".desktop").isEmpty())
                return bus.send(
                    m.createErrorReply("org.freedesktop.portal.Error.Failed", "App info not found"));
        } else if (m.member() == "Get")
            return bus.send(m.createReply(QVariant::fromValue(QDBusVariant(version))));
        else if (m.member() == "ConfigureShortcuts")
            configured = true;
        else if (m.member() == "CreateSession" || m.member() == "BindShortcuts") {
            const auto options = qdbus_cast<QVariantMap>(args.last());
            const auto request = QString(path) + "/request/" + m.service().mid(1).replace('.', '_') + "/" +
                                 options.value("handle_token").toString();
            QVariantMap results;
            if (m.member() == "CreateSession")
                results.insert("session_handle", session);
            else {
                signature = m.signature();
                triggers.clear();
                for (auto item : qdbus_cast<Bindings>(args.at(1)))
                    triggers << item.second.value("preferred_trigger").toString();
                results.insert("shortcuts", QVariant::fromValue(assigned));
            }
            auto reply = QDBusMessage::createSignal(request, "org.freedesktop.portal.Request", "Response");
            reply << response << results;
            bus.send(reply);
            return bus.send(m.createReply(QVariant::fromValue(QDBusObjectPath(request))));
        } else if (m.member() != "Close")
            return false;
        return bus.send(m.createReply());
    }

    void signalEvent(QString name, QString id = "toggle-recording") {
        auto msg = QDBusMessage::createSignal(path, portal, name);
        msg << QVariant::fromValue(QDBusObjectPath(session));
        if (name == "ShortcutsChanged")
            msg << QVariant::fromValue(assigned);
        else
            msg << id << qulonglong(0) << QVariantMap{};
        QDBusConnection::sessionBus().send(msg);
    }
};
} // namespace

class ShortcutTest : public QObject {
    Q_OBJECT
private slots:
    void init() {
        qunsetenv("APPIMAGE");
        qunsetenv("APPDIR");
    }
    void cleanup() {
        auto bus = QDBusConnection::sessionBus();
        bus.unregisterObject(path, QDBusConnection::UnregisterTree);
        bus.unregisterService("org.freedesktop.portal.Desktop");
    }
    void registration() {
        QTemporaryDir data;
        QVERIFY(data.isValid());
        qputenv("XDG_DATA_HOME", data.path().toUtf8());
        qputenv("XDG_DATA_DIRS", data.path().toUtf8());
        auto bus = QDBusConnection::sessionBus();
        FakePortal fake;
        QVERIFY(bus.registerService("org.freedesktop.portal.Desktop"));
        QVERIFY(bus.registerVirtualObject(path, &fake, QDBusConnection::SubPath));
        klipper::GlobalShortcuts manager;
        klipper::ShortcutSettings page(&manager);
        QSignalSpy presses(&manager, &klipper::GlobalShortcuts::activated);
        manager.start();
        QTRY_VERIFY(!manager.pending());
        QVERIFY(manager.needsLauncher());
        page.resize(538, 380);
        page.show();
        QCoreApplication::processEvents();
        auto *toggle = page.findChild<QLabel *>("toggle-replay");
        QVERIFY(toggle);
        QVERIFY(toggle->width() >= toggle->fontMetrics().horizontalAdvance(toggle->text()));
        auto *install = page.findChild<QPushButton *>("installLauncher");
        QVERIFY(install && install->isVisible());
        install->click();
        QTRY_VERIFY(!manager.pending());
        QVERIFY(!manager.needsLauncher());
        QFile entry(data.filePath("applications/hu.pawz.klipper.desktop"));
        QVERIFY(entry.open(QIODevice::ReadOnly));
        QVERIFY(entry.readAll().contains(QCoreApplication::applicationFilePath().toUtf8()));
        QCOMPARE(fake.identity, "hu.pawz.klipper");
        QCOMPARE(fake.signature, "oa(sa{sv})sa{sv}");
        QCOMPARE(fake.triggers, QStringList({"ALT+F9", "ALT+F10", "ALT+SHIFT+F10"}));
        QCOMPARE(manager.binding("toggle-recording"), "Meta+R");
        auto *clip = page.findChild<QLabel *>("save-clip");
        QVERIFY(clip);
        QCOMPARE(clip->text(), "Alt+F10 (window only)");
        QVERIFY(manager.canConfigure());
        manager.configure();
        QTRY_VERIFY(fake.configured);
        fake.signalEvent("Activated", "save-clip");
        fake.signalEvent("Activated");
        fake.signalEvent("Activated");
        fake.signalEvent("Deactivated");
        fake.signalEvent("Activated");
        fake.assigned.append({"save-clip", {{"trigger_description", "Meta+F10"}}});
        fake.signalEvent("ShortcutsChanged");
        QTRY_COMPARE(clip->text(), "Meta+F10");
        QCOMPARE(presses.size(), 2);
        fake.assigned.append({"toggle-replay", {{"trigger_description", "Alt+Shift+F10"}}});
        fake.signalEvent("ShortcutsChanged");
        QTRY_COMPARE(manager.status(), "Global shortcuts are active.");
        QCOMPARE(presses.first().first().toString(), "toggle-recording");

        auto closed = QDBusMessage::createSignal(session, "org.freedesktop.portal.Session", "Closed");
        closed << QVariantMap{};
        QVERIFY(bus.send(closed));
        QTRY_VERIFY(manager.binding("toggle-recording").isEmpty());
        QCOMPARE(clip->text(), "Alt+F10 (window only)");
        fake.version = 0;
        manager.start();
        QTRY_VERIFY(!manager.pending());
        QVERIFY(manager.status().contains("does not provide"));
        fake.version = 1;
        fake.response = 1;
        manager.start();
        QTRY_VERIFY(!manager.pending());
        QVERIFY(manager.status().contains("cancelled"));
        fake.response = 0;
        manager.start();
        QTRY_COMPARE(clip->text(), "Meta+F10");
        QVERIFY(!manager.canConfigure());
    }

    void appImageLauncher() {
        QTemporaryDir data;
        QVERIFY(data.isValid());
        qputenv("XDG_DATA_HOME", data.path().toUtf8());
        qputenv("XDG_DATA_DIRS", data.path().toUtf8());
        qputenv("APPDIR", data.filePath(".mount_test").toUtf8());
        auto bus = QDBusConnection::sessionBus();
        FakePortal fake;
        QVERIFY(bus.registerService("org.freedesktop.portal.Desktop"));
        QVERIFY(bus.registerVirtualObject(path, &fake, QDBusConnection::SubPath));
        const auto first = data.filePath("Klipper 100%.AppImage");
        const auto moved = data.filePath("Moved Klipper.AppImage");
        QFile image(first);
        QVERIFY(image.open(QIODevice::WriteOnly));
        image.close();
        QVERIFY(image.setPermissions(QFile::ReadOwner | QFile::ExeOwner | QFile::WriteOwner));
        const auto entry = data.filePath("applications/hu.pawz.klipper.desktop");
        auto contents = [&] {
            QFile file(entry);
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray{};
        };
        using namespace klipper;
        QVERIFY(!launcher::install(launcher::Action::Install).isEmpty());
        QVERIFY(!QFile::exists(entry));
        qputenv("APPIMAGE", first.toUtf8());
        {
            GlobalShortcuts manager;
            manager.start();
            QTRY_VERIFY(!manager.pending());
            QVERIFY(manager.needsLauncher());
            manager.installLauncher();
            QTRY_COMPARE(manager.binding("toggle-recording"), "Meta+R");
        }
        QVERIFY(contents().contains("Exec=\"" + data.path().toUtf8() + "/Klipper 100%%.AppImage\"\n"));
        QVERIFY(!contents().contains(".mount_test"));
        QVERIFY(!QImage(":/512.png").isNull());
        QCOMPARE(QImage(data.filePath("icons/hicolor/512x512/apps/hu.pawz.klipper.png")),
                 QImage(":/512.png"));

        QVERIFY(image.open(QIODevice::WriteOnly));
        image.write("replacement");
        image.close();
        {
            GlobalShortcuts manager;
            manager.start();
            QTRY_COMPARE(manager.binding("toggle-recording"), "Meta+R");
            QVERIFY(!manager.needsLauncher());
        }
        QVERIFY(image.rename(moved));
        qputenv("APPIMAGE", moved.toUtf8());
        GlobalShortcuts manager;
        ShortcutSettings page(&manager);
        manager.start();
        QTRY_COMPARE(manager.binding("toggle-recording"), "Meta+R");
        QVERIFY(manager.updatingLauncher());
        auto *update = page.findChild<QPushButton *>("installLauncher");
        QVERIFY(update && !update->isHidden());
        QCOMPARE(update->text(), "Update Desktop Entry");
        update->click();
        QTRY_COMPARE(manager.binding("toggle-recording"), "Meta+R");
        QVERIFY(!manager.needsLauncher());
        QVERIFY(contents().contains("Exec=\"" + moved.toUtf8() + "\"\n"));

        QVERIFY(image.rename(first));
        qputenv("APPIMAGE", first.toUtf8());
        manager.start();
        QTRY_VERIFY(!manager.pending());
        QVERIFY(manager.updatingLauncher());
        QFile custom(entry);
        QVERIFY(custom.open(QIODevice::Append));
        custom.write("# user edit\n");
        custom.close();
        const auto edited = contents();
        manager.installLauncher();
        QCOMPARE(contents(), edited);
        QCOMPARE(manager.binding("toggle-recording"), "Meta+R");
        QVERIFY(!manager.needsLauncher());
        QVERIFY(custom.open(QIODevice::WriteOnly));
        custom.write("[Desktop Entry]\nExec=custom\n");
        custom.close();
        manager.start();
        QTRY_VERIFY(!manager.pending());
        QVERIFY(!manager.needsLauncher());
        QCOMPARE(contents(), QByteArray("[Desktop Entry]\nExec=custom\n"));
    }
};
QTEST_MAIN(ShortcutTest)
#include "shortcuts.moc"
