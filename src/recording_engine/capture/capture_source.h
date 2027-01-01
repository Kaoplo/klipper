// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <obs/obs.h>

#include <string>

namespace klipper {

class CaptureSource {
public:
    static obs_source_t *createScreenCapture(const std::string &preferred_id,
                                             const std::string &restoreToken);
    static bool isPipeWire(const std::string &id);
    static std::string restoreToken(obs_source_t *source);
};
} // namespace klipper
