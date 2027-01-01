// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>
#include <QMetaType>
#include <QString>

namespace klipper {
struct EncoderChoice {
    QString id;
    QString label;
};
using EncoderChoices = QList<EncoderChoice>;
} // namespace klipper

Q_DECLARE_METATYPE(klipper::EncoderChoices)
