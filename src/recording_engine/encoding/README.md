# Encoder creation

[EncoderFactory](encoder_factory.cpp) creates OBS video and audio encoders. [RecordingEngine](../recording_engine.cpp) selects the backend and coordinates sharing encoders between file recording and replay.

Automatic H.264 selection considers NVENC, VA-API and software x264. A registered encoder may still fail on the active driver. When changing selection, check the [GUI choices](../../frontend/encoder_choice.h) and test both automatic and explicit selection.
