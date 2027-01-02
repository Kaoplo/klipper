# Capture sources

[capture_source.cpp](capture_source.cpp) selects a video source from registered OBS inputs, taking the preferred source into account. PipeWire uses the desktop portal for screen selection. X11 can use shared-memory capture.

[audio_capture_source.cpp](audio_capture_source.cpp) creates the desktop and microphone sources through PulseAudio. The [routing rules](../audio/README.md) determine which tracks receive each input.

For missing sources, check [plugin loading](../core/module_loader.cpp) before debugging permissions or device IDs.
