// SPDX-FileCopyrightText: 2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "runtime_paths.h"

#include <glib.h>
#include <memory>
#include <stdexcept>

#ifdef __linux__
#include <dlfcn.h>
#include <obs/obs.h>
#include <obs/util/bmem.h>
#endif

namespace fs = std::filesystem;

namespace klipper {

#if defined(_WIN32)
const std::vector<std::string> RuntimePaths::modules = {
    "win-capture", "win-wasapi", "obs-x264", "obs-ffmpeg", "obs-nvenc", "obs-qsv11",
};
#else
const std::vector<std::string> RuntimePaths::modules = {
    "linux-capture", "linux-pipewire", "linux-pulseaudio", "obs-x264", "obs-ffmpeg", "obs-nvenc",
};
#endif

RuntimePaths RuntimePaths::native(const fs::path &prefix) {
#if defined(_WIN32)
    return {"obs-plugins/64bit", "data/obs-plugins", "libobs-d3d11", "ffmpeg", {}};
#else
    const auto layout = fs::exists(prefix / "lib/obs-modules/core/obs-ffmpeg.so")
                            ? "obs-modules/core" : "obs-plugins";
    const std::unique_ptr<char, decltype(&g_free)> program(g_find_program_in_path("ffmpeg"), &g_free);
    const auto command = program ? fs::absolute(program.get()).string() : "";
    return {prefix / "lib" / layout, prefix / "share/obs" / layout, "libobs-opengl", command, {}};
#endif
}

RuntimePaths RuntimePaths::portable(const fs::path &executable) {
    if (!executable.is_absolute() || executable.parent_path().filename() != "bin")
        throw std::invalid_argument("Portable Klipper must run from an absolute bin directory");
    const auto prefix = executable.parent_path().parent_path();
    return {prefix / "lib/obs-modules/core", prefix / "share/obs/obs-modules/core",
            (prefix / "lib/libobs-opengl.so").string(), (prefix / "bin/ffmpeg").string(), prefix};
}

std::string RuntimePaths::validationError() const {
    if (portablePrefix.empty())
        return {};

    // Allow versioned libraries linked inside the bundle, never links to the host.
    const auto bundledFile = [this](const fs::path &path) {
        std::error_code ec;
        if (!fs::is_regular_file(path, ec))
            return false;
        const auto target = fs::canonical(path, ec);
        if (ec)
            return false;
        const auto relative = target.lexically_relative(portablePrefix);
        return !relative.empty() && *relative.begin() != "..";
    };
    for (const auto *name : {"ffmpeg", "obs-ffmpeg-mux", "obs-nvenc-test"}) {
        const auto file = portablePrefix / "bin" / name;
        if (!bundledFile(file) || !g_file_test(file.string().c_str(), G_FILE_TEST_IS_EXECUTABLE))
            return "Missing or non-executable bundled program: " + file.string();
    }
    for (const auto &file : {portablePrefix / "lib/libobs.so", fs::path(graphicsModule),
                             portablePrefix / "share/obs/libobs/default.effect",
                             portablePrefix / "share/obs/libobs/format_conversion.effect"}) {
        if (!bundledFile(file))
            return "Missing or external OBS runtime file: " + file.string();
    }
    for (const auto &name : modules) {
        for (const auto &file : {pluginDirectory / (name + ".so"), pluginData / name / "locale/en-US.ini"}) {
            if (!bundledFile(file))
                return "Missing or external OBS module file: " + file.string();
        }
    }
    return {};
}

#ifdef __linux__
// The dynamic loader resolves libobs before main(). Verify its origin as
// well as the data path libobs actually selects, including any cwd override.
void RuntimePaths::verifyLoadedObs() const {
    Dl_info info{};
    if (!dladdr(reinterpret_cast<const void *>(&obs_get_version), &info) ||
        !fs::equivalent(info.dli_fname, portablePrefix / "lib/libobs.so"))
        throw std::runtime_error("Loaded libobs from outside the Klipper package");
    for (const auto *name : {"default.effect", "format_conversion.effect"}) {
        const std::unique_ptr<char, decltype(&bfree)> file(obs_find_data_file(name), &bfree);
        if (!file || !fs::equivalent(file.get(), portablePrefix / "share/obs/libobs" / name))
            throw std::runtime_error(std::string("Unexpected libobs data path for ") + name);
    }
}
#endif

} // namespace klipper
