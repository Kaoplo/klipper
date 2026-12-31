#pragma once
#include <QWidget>

namespace klipper {
class GlobalShortcuts;
class ShortcutSettings : public QWidget {
public:
    explicit ShortcutSettings(GlobalShortcuts *manager);
};
} // namespace klipper
