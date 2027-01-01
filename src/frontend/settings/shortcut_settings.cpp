// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "shortcut_settings.h"
#include "frontend/shortcuts/global_shortcuts.h"
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

namespace klipper {
ShortcutSettings::ShortcutSettings(GlobalShortcuts *manager) {
    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(14);
    auto *status = new QHBoxLayout;
    auto *icon = new QLabel;
    icon->setPixmap(style()->standardIcon(QStyle::SP_MessageBoxWarning).pixmap(20, 20));
    auto *message = new QLabel;
    message->setTextFormat(Qt::PlainText);
    message->setObjectName("shortcutStatus");
    message->setWordWrap(true);
    status->addWidget(icon);
    status->addWidget(message, 1);
    layout->addLayout(status);

    auto *box = new QGroupBox("Key bindings");
    auto *form = new QGridLayout(box);
    form->setColumnStretch(1, 1);
    form->setHorizontalSpacing(24);
    form->setVerticalSpacing(14);
    form->setContentsMargins(16, 24, 16, 16);
    int row = 0;
    QMap<QString, QLabel *> labels;
    for (auto action : shortcutActions) {
        auto *label = new QLabel;
        label->setTextFormat(Qt::PlainText);
        label->setObjectName(action.id);
        label->setWordWrap(true);
        labels.insert(action.id, label);
        form->addWidget(new QLabel(action.description), row, 0);
        form->addWidget(label, row++, 1);
    }
    layout->addWidget(box);
    auto *configure = new QPushButton("Configure Shortcuts…");
    auto *retry = new QPushButton("Retry Registration");
    auto *install = new QPushButton("Install Desktop Entry");
    install->setObjectName("installLauncher");
    for (auto *button : {configure, retry, install}) {
        button->setAutoDefault(false);
        layout->addWidget(button, 0, Qt::AlignLeft);
    }
    auto *help = new QLabel;
    help->setWordWrap(true);
    layout->addWidget(help);
    layout->addStretch();
    auto refresh = [=] {
        const bool pending = manager && manager->pending();
        const bool editable = manager && manager->canConfigure();
        bool local = false;
        for (auto action : shortcutActions) {
            const QString binding = manager ? manager->binding(action.id) : QString();
            local |= binding.isEmpty();
            labels[action.id]->setText(binding.isEmpty() ? QString(action.keys) + " (window only)" : binding);
        }
        icon->setVisible(local && !pending);
        message->setText(manager ? manager->status() : "Global shortcuts are unavailable.");
        configure->setVisible(editable);
        const bool missing = manager && manager->needsLauncher();
        const bool update = manager && manager->updatingLauncher();
        install->setText(update ? "Update Desktop Entry" : "Install Desktop Entry");
        install->setEnabled(!pending);
        install->setVisible(missing);
        retry->setVisible(manager && local && !pending && !editable && !missing);
        if (missing) {
            help->setText(update ? "Point the applications menu launcher to this AppImage."
                                 : "Add a launcher for this build and retry shortcut registration.");
            return;
        }
        help->setText(pending ? "Check for a desktop approval dialog."
                      : editable
                          ? "Your desktop manages these bindings. Changes take effect immediately."
                          : "Check your desktop’s shortcut settings and GlobalShortcuts portal support.");
    };
    if (manager) {
        connect(manager, &GlobalShortcuts::changed, this, refresh);
        connect(configure, &QPushButton::clicked, manager, &GlobalShortcuts::configure);
        connect(install, &QPushButton::clicked, manager, &GlobalShortcuts::installLauncher);
        connect(retry, &QPushButton::clicked, manager, &GlobalShortcuts::start);
    }
    refresh();
}
} // namespace klipper
