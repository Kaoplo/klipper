// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "recording_engine/config/recording_config.h"
#include "runtime_paths.h"

#include <glib.h>

#include <future>

struct wl_display;

namespace klipper {

class ObsContext {
public:
    ~ObsContext();

    bool initialize(const RecordingConfig &config, const RuntimePaths &paths);
    void shutdown();

    bool isInitialized() const { return initialized_; }

private:
    void startGlibMainLoop();
    void stopGlibMainLoop();

    static void log_callback(int log_level, const char *format, va_list args, void *param);

    bool configure(const RecordingConfig &config, const RuntimePaths &paths);
    wl_display *display_ = nullptr;
    bool started_ = false;
    bool initialized_ = false;
    GMainLoop *glib_loop_ = nullptr;
    std::future<void> glib_thread_;
};
} // namespace klipper
