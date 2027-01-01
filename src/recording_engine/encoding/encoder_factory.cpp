// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "recording_engine/encoding/encoder_factory.h"

#include <unordered_set>

namespace klipper {

obs_encoder_t *EncoderFactory::createVideoEncoder(const RecordingConfig &config) {
    obs_encoder_t *encoder =
        obs_video_encoder_create(config.video_encoder_id.c_str(), "video_encoder", nullptr, nullptr);
    if (!encoder)
        return nullptr;

    obs_data_t *settings = obs_data_create();
    obs_data_set_int(settings, "bitrate", config.video_bitrate_kbps);
    // Replays start on a keyframe. Keep the interval short for brief clips.
    obs_data_set_int(settings, "keyint_sec", config.replay_buffer_max_time_sec < 2 ? 1 : 2);
    obs_encoder_update(encoder, settings);
    obs_data_release(settings);

    obs_encoder_set_video(encoder, obs_get_video());
    return encoder;
}

obs_encoder_t *EncoderFactory::createAudioEncoder(const RecordingConfig &config, size_t mixer) {
    const auto name = "audio_encoder_" + std::to_string(mixer);
    obs_encoder_t *encoder =
        obs_audio_encoder_create(config.audio_encoder_id.c_str(), name.c_str(), nullptr, mixer, nullptr);
    if (!encoder)
        return nullptr;

    obs_data_t *settings = obs_data_create();
    obs_data_set_int(settings, "bitrate", config.audio_bitrate_kbps);
    obs_encoder_update(encoder, settings);
    obs_data_release(settings);

    obs_encoder_set_audio(encoder, obs_get_audio());
    return encoder;
}

std::vector<EncoderFactory::VideoOption> EncoderFactory::videoOptions() {
    // Registration order varies. Prefer texture input within each backend,
    // and use this ordering for automatic H.264 selection as well.
    struct Family {
        const char *label;
        bool automaticCandidate;
        std::vector<const char *> ids;
    };
    static const Family families[] = {
        {"NVENC H.264 (GPU)", true, {"obs_nvenc_h264_tex", "obs_nvenc_h264_cuda", "ffmpeg_nvenc"}},
        {"VA-API H.264 (GPU)", true, {"ffmpeg_vaapi_tex", "ffmpeg_vaapi"}},
        {"NVENC HEVC (GPU)", false, {"obs_nvenc_hevc_tex", "obs_nvenc_hevc_cuda", "ffmpeg_hevc_nvenc"}},
        {"VA-API HEVC (GPU)", false, {"hevc_ffmpeg_vaapi_tex", "hevc_ffmpeg_vaapi"}},
        {"NVENC AV1 (GPU)", false, {"obs_nvenc_av1_tex", "obs_nvenc_av1_cuda"}},
        {"VA-API AV1 (GPU)", false, {"av1_ffmpeg_vaapi_tex", "av1_ffmpeg_vaapi"}},
        {"x264 H.264 (CPU)", true, {"obs_x264"}},
        {"SVT-AV1 (CPU)", false, {"ffmpeg_svt_av1"}},
    };

    std::unordered_set<std::string> available;
    const char *id = nullptr;
    for (size_t i = 0; obs_enum_encoder_types(i, &id); ++i) {
        if (obs_get_encoder_type(id) == OBS_ENCODER_VIDEO &&
            !(obs_get_encoder_caps(id) & (OBS_ENCODER_CAP_INTERNAL | OBS_ENCODER_CAP_DEPRECATED)))
            available.insert(id);
    }
    std::vector<VideoOption> options;
    for (const auto &family : families) {
        for (auto candidate : family.ids) {
            if (available.count(candidate)) {
                options.push_back({candidate, family.label, family.automaticCandidate});
                break;
            }
        }
    }
    return options;
}
} // namespace klipper
