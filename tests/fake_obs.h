#pragma once
#include <string>

namespace fake {
enum class Failure { None, Video, Audio, Screen, Encoder, File, Replay };
inline Failure failure{};
inline int live = 0, starts = 0, saves = 0;
inline bool ready = false;
inline std::string desktop, microphone;
void stopped(bool replay, int code);
void saved(const std::string &path);
} // namespace fake
