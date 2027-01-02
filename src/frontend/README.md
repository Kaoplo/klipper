# Qt frontend

[main.cpp](main.cpp) starts Qt and handles diagnostic launches. [MainWindow](main_window.cpp) translates button clicks and [shortcuts](shortcuts/README.md) into recording actions and updates the controls from engine state.

[EngineWorker](engine_worker.cpp) runs the recording engine on a worker thread. Keep OBS operations there so device initialization and output changes leave the GUI responsive.

[SettingsWindow](settings_window.cpp) assembles the [settings pages](settings/README.md). [encoder_choice.h](encoder_choice.h) maps the UI selection to engine encoder options.
