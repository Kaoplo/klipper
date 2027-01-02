# OBS runtime

[RuntimePaths](runtime_paths.cpp) resolves libraries, module data and helper locations for native and portable installations. [ObsContext](obs_context.cpp) manages OBS startup, graphics, audio and shutdown. [ModuleLoader](module_loader.cpp) loads the selected plugins with their data directories.

For a module that works only on the build machine, compare the [staged layout](../../../packaging/appimage/stage.sh) with the paths used here. The [runtime path tests](../../../tests/runtime_paths.cpp) cover discovery without starting a recording.
