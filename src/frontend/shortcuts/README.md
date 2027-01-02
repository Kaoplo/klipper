# Desktop shortcuts

[GlobalShortcuts](global_shortcuts.cpp) communicates with the desktop’s GlobalShortcuts portal over D-Bus. The desktop controls permission and key assignment. Window shortcuts remain available when Klipper has focus.

[DesktopLauncher](desktop_launcher.cpp) manages the desktop entry used to identify the AppImage. Moving the executable can leave its launcher pointing to the old path. See [launcher repair](../../../docs/linux-guide.md#installing-an-appimage) and the [D-Bus tests](../../../tests/shortcuts.cpp).
