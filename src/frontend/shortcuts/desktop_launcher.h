// SPDX-FileCopyrightText: 2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <QString>

namespace klipper::launcher {
enum class Action { None, Install, Update };
Action appImageAction();
QString install(Action action);
} // namespace klipper::launcher
