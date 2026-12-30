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
