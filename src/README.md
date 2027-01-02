# Application source

The `klipper-gui` target starts in [frontend/main.cpp](frontend/main.cpp). The older [standalone entry point](main.cpp) is outside the GUI target. See [CMakeLists.txt](../CMakeLists.txt) for the compiled sources.

A button or shortcut in the [Qt frontend](frontend/README.md) queues a command for `EngineWorker`. The worker calls the [recording engine](recording_engine/README.md), then sends state back to the window. Recording and replay can be active together.

For a new setting, trace the value from the [settings dialog](frontend/settings/README.md) through [RecordingConfig](recording_engine/config/README.md) to the subsystem that consumes it. Run the [regression tests](../tests/README.md) after changing behavior.
