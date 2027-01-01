// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#include "video_only.h"
#include <glib.h>
#include <glib/gstdio.h>
#include <filesystem>
#include <iostream>
#include <vector>

namespace klipper {
// OBS's FFmpeg outputs require an audio encoder even with no capture sources.
// Stream-copy just the video and replace the completed MP4 only on success.
bool finalizeVideoOnly(const std::string &path, const std::string &ffmpeg) {
    if (path.empty() || ffmpeg.empty())
        return false;
    auto folder = (std::filesystem::u8path(path).parent_path() / ".klipper-XXXXXX").u8string();
    if (!g_mkdtemp(folder.data()))
        return false;
    const auto temp = folder + "/video.mp4";
    std::vector<std::string> command = {ffmpeg, "-nostdin", "-loglevel", "error", "-i", path,
                                        "-map",   "0:v:0",    "-c:v",      "copy",  temp};
    std::vector<char *> args;
    for (auto &arg : command)
        args.push_back(arg.data());
    args.push_back(nullptr);
    int status = 0;
    const bool ok = g_spawn_sync(nullptr, args.data(), nullptr, G_SPAWN_DEFAULT, nullptr, nullptr,
                                 nullptr, nullptr, &status, nullptr) &&
                    status == 0 && g_rename(temp.c_str(), path.c_str()) == 0;
    if (!ok) {
        g_unlink(temp.c_str());
        std::cerr << "Could not remove silent audio track from " << path << '\n';
    }
    g_rmdir(folder.c_str());
    return ok;
}
} // namespace klipper
