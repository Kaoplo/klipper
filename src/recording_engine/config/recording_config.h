// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>
#include <string>

namespace klipper {
enum class AudioTrackMode { Single, Separate, MixedAndSeparate };

struct RecordingConfig {
    // VIDEO
    uint32_t base_width = 0;
    uint32_t base_height = 0;
    uint32_t output_width = 1920;
    uint32_t output_height = 1080;
    uint32_t fps_num = 60;
    uint32_t fps_den = 1;

#if defined(_WIN32)
    std::string graphics_module = "libobs-d3d11";
#else
    std::string graphics_module = "libobs-opengl";
#endif

    // AUDIO
    uint32_t sample_rate = 48000;
    bool capture_desktop_audio = true;
    bool capture_microphone = false;
    std::string desktop_audio_device_id = "default";
    std::string microphone_device_id = "default";

    AudioTrackMode track_mode = AudioTrackMode::Single;

    // ENCODING
    std::string video_encoder_id = "obs_x264";
    int video_bitrate_kbps = 10000;
    std::string audio_encoder_id = "ffmpeg_aac";
    int audio_bitrate_kbps = 128;

    // CAPTURE
    bool remember_screen = true;
#if defined(_WIN32)
    std::string preferred_capture_source_id = "monitor_capture";
#else
    std::string preferred_capture_source_id = "pipewire-screen-capture-source";
#endif

    // OUTPUT
    // Filename template using the same OBS placeholders as the replay buffer.
    std::string recording_directory = ".";
    std::string recording_template = "Rekording-%CCYY-%MM-%DD %hh-%mm-%ss.mp4";

    // REPLAY BUFFER
    // shares encoder settings with recording
    std::string replay_buffer_directory = "./klipper_replays";
    std::string replay_template = "Klip-%CCYY-%MM-%DD %hh-%mm-%ss.mp4";
    int replay_buffer_max_time_sec = 30;

#if defined(_WIN32)
    std::string plugin_bin_dir = "obs-plugins/64bit";
    std::string plugin_data_dir = "data/obs-plugins";
#else
    // PLUGIN LOCATIONS
    std::string plugin_bin_dir = "/usr/lib/obs-plugins";
    std::string plugin_data_dir = "/usr/share/obs/obs-plugins";
#endif
};

} // namespace klipper
