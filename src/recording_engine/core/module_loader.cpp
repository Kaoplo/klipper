// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "module_loader.h"

#include <obs/obs.h>

#include <cstdio>
#include <filesystem>
#include <vector>

namespace fs = std::filesystem;

namespace klipper {

void ModuleLoader::load(const std::string &bin_dir, const std::string &data_root,
                        const std::vector<std::string> &wanted) {
#if defined(_WIN32)
    constexpr auto extension = ".dll";
#else
    constexpr auto extension = ".so";
#endif
    for (const auto &name : wanted) {
        const auto binary = (fs::path(bin_dir) / (name + extension)).string();
        const auto data = (fs::path(data_root) / name).string();
        if (!fs::is_regular_file(binary)) {
            fprintf(stderr, "OBS module not found: %s\n", binary.c_str());
            continue;
        }
        obs_module_t *module = nullptr;
        const int code = obs_open_module(&module, binary.c_str(), data.c_str());
        if (code != MODULE_SUCCESS || !module) {
            fprintf(stderr, "Failed to open OBS module %s (code %d)\n", binary.c_str(), code);
            continue;
        }
        if (!obs_init_module(module))
            fprintf(stderr, "Failed to initialize OBS module %s (data: %s)\n", binary.c_str(), data.c_str());
    }
}

void ModuleLoader::printRegisteredTypes() {
    const char *id = nullptr;

    printf(" --- registered input source types --- \n");
    for (size_t i = 0; obs_enum_input_types(i, &id); i++) {
        printf("    %s\n", id);
    }

    printf(" --- registered encoder types ---\n");
    for (size_t i = 0; obs_enum_encoder_types(i, &id); i++) {
        printf("    %s\n", id);
    }
    printf("-------------------\n");
}
} // namespace klipper
