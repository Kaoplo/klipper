// SPDX-FileCopyrightText: 2026-2027 Kaoplo
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <string>
#include <vector>

namespace fake {
enum class Failure { None, Video, Audio, Screen, Encoder, File, Replay };
inline Failure failure{};
inline int live = 0, starts = 0, saves = 0;
inline std::vector<std::string> registered, attempted;
inline std::vector<unsigned> mixers, mixerMasks, attached;
inline bool rejectHardware = false;
inline bool pipeWireAvailable = true;
inline std::string suppliedToken, portalToken;
inline int screenRequests = 0;
inline bool ready = false;
inline std::string desktop, microphone;
void stopped(bool replay, int code);
void saved(const std::string &path);
} // namespace fake
