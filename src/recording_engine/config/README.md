# Recording configuration

[recording_config.h](recording_config.h) defines the values the engine receives for capture, audio, encoding and output. These defaults also apply when callers construct a configuration directly.

The [Qt preferences layer](../../frontend/settings/preferences.cpp) supplies user-specific paths and saved choices. Keep settings storage there so the engine can accept a configuration without opening a settings dialog.
