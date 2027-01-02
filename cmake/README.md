# CMake build helpers

The root [CMakeLists.txt](../CMakeLists.txt) defines the targets and invokes these scripts.

- [GenerateBuildInfo.cmake](GenerateBuildInfo.cmake) fills [build_info.h.in](build_info.h.in) with version and revision information for startup logs and **About**.
- [CopyHelper.cmake](CopyHelper.cmake) stages OBS helper executables for the GUI. A working libobs installation also needs the matching muxer and encoder probe.

See [development setup](../docs/development.md#locating-obs-helpers) for helper overrides.
