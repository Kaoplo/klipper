# Automated tests

Configure the [development build](../docs/development.md#build) with `BUILD_TESTING=ON`. Run from the repository root.

```bash
ctest --test-dir build/dev --output-on-failure --no-tests=error
```

| CTest name | Coverage |
| --- | --- |
| `runtime-paths` | [Native and portable runtime discovery](runtime_paths.cpp) |
| `regression` | [Engine and frontend behavior](regression.cpp) using [simulated OBS calls](fake_obs.cpp) |
| `shortcuts` | [Portal and launcher behavior](shortcuts.cpp) using a private D-Bus session |

Install `dbus-run-session` before configuring to include the shortcut suite. Use `-R shortcuts` to select it. Real desktop permissions, drivers and captured media need [manual checks](../docs/development.md#manual-recording-checks).
