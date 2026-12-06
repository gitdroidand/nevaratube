#pragma once
#include <cstdint>
#include <string>

namespace nt {

enum class TaskState : int { Queued = 0, Running, Done, Failed, Cancelled };

struct DownloadTask {
    std::uint64_t id = 0;
    std::string url;
    std::string outputDir;
    std::string format;      // mp4, mp4-1080, mp4-720, mp4-480, mp3, m4a
    std::string title;       // filled when known
    TaskState state = TaskState::Queued;
    double progress = 0.0;   // 0..100
    std::string speed;       // e.g. "2.4MiB/s"
    std::string eta;         // e.g. "00:42"
    std::string error;
};

}  // namespace nt
