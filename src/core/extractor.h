#pragma once
#include <atomic>
#include <expected>
#include <functional>
#include <string>
#include <string_view>

#include "core/download_task.h"

namespace nt {

struct VideoInfo {
    std::string title;
    std::string duration;
    std::string thumbnail;
};

// Partial update: percent < 0 and empty strings mean "unchanged".
struct Progress {
    double percent = -1.0;
    std::string speed;
    std::string eta;
    std::string title;
};

using ProgressFn = std::function<void(const Progress&)>;

// Engine abstraction. Desktop uses yt-dlp through IProcess; Android reaches it through Kotlin.
class IExtractor {
public:
    virtual ~IExtractor() = default;
    virtual std::expected<VideoInfo, std::string> fetchInfo(std::string_view url) = 0;
    // Blocking. Called on a worker thread.
    virtual std::expected<void, std::string> download(const DownloadTask& task,
                                                      const ProgressFn& onProgress,
                                                      const std::atomic<bool>& cancel) = 0;
};

}  // namespace nt
