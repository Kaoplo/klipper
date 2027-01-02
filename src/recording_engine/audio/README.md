# Audio routing

[audio_routing.h](audio_routing.h) translates the selected inputs and track layout into OBS mixer masks. Each bit selects a mix. In mixed-plus-separate mode, desktop audio feeds mixes 0 and 1 (`0b011`) and the microphone feeds mixes 0 and 2 (`0b101`).

Device creation belongs to [capture](../capture/audio_capture_source.cpp). When testing routing changes, check individual tracks as well as playback of the default mix. The [video-only output path](../output/video_only.cpp) handles recordings with audio disabled.
