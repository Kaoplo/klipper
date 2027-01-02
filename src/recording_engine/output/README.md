# File and replay outputs

[RecordingOutput](recording_output.cpp) writes a continuous recording. [ReplayBufferOutput](replay_buffer_output.cpp) keeps recent encoded media and saves a clip on request.

[output_events.h](output_events.h) tracks OBS completion notifications. Avoid holding a callback’s lock across an OBS call that can trigger the callback. Test stopping either output while the other stays active.

[video_only.cpp](video_only.cpp) uses FFmpeg to remove the silent audio track when audio is disabled. Check both the final streams and preservation of the original file on failure.
