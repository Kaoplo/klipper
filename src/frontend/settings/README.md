# Recording preferences

[SettingsWindow](../settings_window.cpp) combines [video](video_settings.cpp), [audio](audio_settings.cpp), [output](output_settings.cpp) and [shortcut](shortcut_settings.cpp) controls. [Preferences](preferences.cpp) handles persistence with Qt’s `QSettings`.

When adding a recording option, check the default in [RecordingConfig](../../recording_engine/config/recording_config.h), the editor’s allowed values and the saved value on reopening. Test both a successful apply and recovery after a rejected change. Keep portal restore tokens out of bug reports.
