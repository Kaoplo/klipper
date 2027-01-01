// SPDX-FileCopyrightText: 2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace klipper {

// Installation details are independent of saved recording settings.
struct RuntimePaths {
    static RuntimePaths native(const std::filesystem::path &prefix = "/usr");
    static RuntimePaths portable(const std::filesystem::path &executable);
    static const std::vector<std::string> modules;

    std::filesystem::path pluginDirectory;
    std::filesystem::path pluginData;
    std::string graphicsModule;
    std::string ffmpeg;
    std::filesystem::path portablePrefix;

    std::string validationError() const;
#ifdef __linux__
    void verifyLoadedObs() const;
#endif
};

} // namespace klipper
