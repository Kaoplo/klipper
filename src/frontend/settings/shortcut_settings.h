// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <QWidget>

namespace klipper {
class GlobalShortcuts;
class ShortcutSettings : public QWidget {
public:
    explicit ShortcutSettings(GlobalShortcuts *manager);
};
} // namespace klipper
