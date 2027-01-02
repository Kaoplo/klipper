# Recording engine

[RecordingEngine](recording_engine.h) exposes recording, replay and clip-saving operations to the [Qt worker](../frontend/engine_worker.cpp). Its [implementation](recording_engine.cpp) coordinates the lifetime of the libobs objects shared by both outputs.

1. Read the [configuration](config/README.md) and initialize the [OBS context and plugins](core/README.md).
2. Create [capture sources](capture/README.md) and assign [audio mixes](audio/README.md).
3. Select and create [encoders](encoding/README.md) for the [file and replay outputs](output/README.md).

Stopping an output and saving a clip can finish asynchronously. Check the completion events before reporting success or tearing down shared resources.
