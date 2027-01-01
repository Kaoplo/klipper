// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <obs/obs.h>
#include <chrono>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <optional>
#include <utility>

namespace klipper {

// OBS callbacks run on backend threads. The worker consumes notifications
// between commands. At shutdown it must also wait for pending writes.
class OutputEvents {
public:
    void connect(obs_output_t *output, bool replay = false) {
        handler_ = obs_output_get_signal_handler(output);
        replay_ = replay;
        signal_handler_connect(handler_, "stop", onStop, this);
        if (replay_)
            signal_handler_connect(handler_, "saved", onSaved, this);
    }

    bool start(obs_output_t *output) {
        {
            std::lock_guard lock(mutex_);
            if (running_)
                return false;
            running_ = true;
            stopped_.reset();
            saved_ = false;
        }
        // Never hold the callback lock across a libobs call.
        if (obs_output_start(output))
            return true;
        std::lock_guard lock(mutex_);
        running_ = false;
        return false;
    }

    void waitForStop() {
        std::unique_lock lock(mutex_);
        if (!finished_.wait_for(lock, std::chrono::seconds(5), [this] { return !running_; }))
            std::cerr << "Timed out waiting for OBS output to stop\n";
    }

    void disconnect() {
        signal_handler_disconnect(handler_, "stop", onStop, this);
        if (replay_)
            signal_handler_disconnect(handler_, "saved", onSaved, this);
    }

    std::optional<int> takeStop() {
        std::lock_guard lock(mutex_);
        return std::exchange(stopped_, std::nullopt);
    }

    bool takeSaved() {
        std::lock_guard lock(mutex_);
        return std::exchange(saved_, false);
    }

private:
    static void onStop(void *self, calldata_t *data) {
        auto &events = *static_cast<OutputEvents *>(self);
        std::lock_guard lock(events.mutex_);
        events.stopped_ = static_cast<int>(calldata_int(data, "code"));
        events.running_ = false;
        events.finished_.notify_all();
    }

    static void onSaved(void *self, calldata_t *) {
        auto &events = *static_cast<OutputEvents *>(self);
        std::lock_guard lock(events.mutex_);
        events.saved_ = true;
    }

    signal_handler_t *handler_ = nullptr;
    bool replay_ = false;
    std::mutex mutex_;
    std::condition_variable finished_;
    bool running_ = false;
    std::optional<int> stopped_;
    bool saved_ = false;
};

} // namespace klipper
