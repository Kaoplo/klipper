// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "recording_engine/core/obs_context.h"
#include "recording_engine/core/module_loader.h"
#include "recording_engine/config/recording_config.h"

#include <obs/obs.h>

#include <cstdio>
#include <filesystem>
#include <iostream>
#include <vector>

namespace klipper {
namespace {
#if defined(_WIN32)
const std::vector<std::string> kWantedModules = {"win-capture", "win-wasapi", "obs-x264",
                                                 "obs-ffmpeg",  "obs-nvenc",  "obs-qsv11"};
#else
const std::vector<std::string> kWantedModules = {
    "linux-capture", "linux-pipewire", "linux-pulseaudio", "obs-x264", "obs-ffmpeg", "obs-nvenc",
};
#endif
} // namespace

ObsContext::~ObsContext() {
    shutdown();
}
#if !defined(_WIN32)
void ObsContext::startGlibMainLoop() {
    GMainContext *ctx = g_main_context_default();
    glib_loop_ = g_main_loop_new(ctx, FALSE);
    glib_thread_ = std::async(std::launch::async, [this]() { g_main_loop_run(glib_loop_); });
}

void ObsContext::stopGlibMainLoop() {
    if (glib_loop_) {
        if (glib_thread_.valid()) {
            // A reset failure can precede entry into run(), so the first
            // quit may be lost. Retry without spinning until the loop exits.
            do {
                g_main_loop_quit(glib_loop_);
            } while (glib_thread_.wait_for(std::chrono::milliseconds(10)) != std::future_status::ready);
            glib_thread_.get();
        }
        g_main_loop_unref(glib_loop_);
        glib_loop_ = nullptr;
    }
}
#else
void ObsContext::startGlibMainLoop() {
}
void ObsContext::stopGlibMainLoop() {
}
#endif

void ObsContext::log_callback(int log_level, const char *format, va_list args, void *param) {
    if (log_level > LOG_INFO) {
        return;
    }
    vprintf(format, args);
    printf("\n");
}

bool ObsContext::initialize(const RecordingConfig &config) {
    shutdown();
    base_set_log_handler(log_callback, nullptr);

    if (!obs_startup("en_US", nullptr, nullptr)) {
        std::cerr << "failed to initialize obs core\n";
        return false;
    }

    started_ = true;
    try {
        if (configure(config)) {
            initialized_ = true;
            return true;
        }
    } catch (const std::exception &error) {
        std::cerr << "OBS configuration failed: " << error.what() << '\n';
    }
    shutdown();
    return false;
}

bool ObsContext::configure(const RecordingConfig &config) {
    startGlibMainLoop();

    // obs_reset_video/audio MUST happen before modules load
    // some modules need the graphics context to already exist
    obs_video_info ovi = {};
    ovi.graphics_module = config.graphics_module.c_str();
    ovi.fps_num = config.fps_num;
    ovi.fps_den = config.fps_den;
    ovi.base_width = config.base_width;
    ovi.base_height = config.base_height;
    ovi.output_width = config.output_width;
    ovi.output_height = config.output_height;
    ovi.output_format = VIDEO_FORMAT_NV12;
    ovi.adapter =
        0; // for now we use the first adapter for transcoding. could implement changing this in the future
    ovi.gpu_conversion = true;

    if (obs_reset_video(&ovi) != OBS_VIDEO_SUCCESS) {
        std::cerr << "failed to reset video\n";
        return false;
    }

    obs_audio_info oai = {};
    oai.samples_per_sec = config.sample_rate;
    oai.speakers = SPEAKERS_STEREO;

    if (!obs_reset_audio(&oai)) {
        std::cerr << "failed to reset audio\n";
        return false;
    }

    auto bin = config.plugin_bin_dir;
    auto data = config.plugin_data_dir;
    if (bin == "/usr/lib/obs-plugins" && data == "/usr/share/obs/obs-plugins" &&
        std::filesystem::exists("/usr/lib/obs-modules/core/obs-ffmpeg.so")) {
        bin = "/usr/lib/obs-modules/core";
        data = "/usr/share/obs/obs-modules/core";
    }
    ModuleLoader::load(bin, data, kWantedModules);
    obs_post_load_modules();
    ModuleLoader::printRegisteredTypes();

    return true;
}

void ObsContext::shutdown() {
    if (!started_)
        return;
    stopGlibMainLoop();
    obs_shutdown();
    started_ = false;
    initialized_ = false;
}
} // namespace klipper
