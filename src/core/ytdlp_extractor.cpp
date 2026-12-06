#include "core/ytdlp_extractor.h"

#include "core/ytdlp_parse.h"

namespace nt {
namespace {
using Err = std::unexpected<std::string>;
}

std::expected<VideoInfo, std::string> YtDlpExtractor::fetchInfo(std::string_view url) {
    std::string lastLine, errorLine;

    const int rc = proc_.run(
        "yt-dlp", buildInfoArgs(url),
        [&](std::string_view line) {
            if (isErrorLine(line))
                errorLine = stripAnsi(line);
            else if (!line.empty())
                lastLine = std::string(line);
        },
        nullptr);

    if (rc == kSpawnFailed) return Err{"yt-dlp was not found or could not be started"};
    if (rc != 0) return Err{errorLine.empty() ? std::string("Failed to fetch video info") : errorLine};

    if (auto info = parseInfoLine(lastLine)) return *info;
    return Err{"Unexpected output from yt-dlp"};
}

std::expected<void, std::string> YtDlpExtractor::download(const DownloadTask& task,
                                                          const ProgressFn& onProgress,
                                                          const std::atomic<bool>& cancel) {
    std::string errorLine;
    const int rc = proc_.run(
        "yt-dlp", buildDownloadArgs(task),
        [&](std::string_view line) {
            if (auto p = parseProgressLine(line)) {
                onProgress(*p);
            } else if (auto t = parseTitleLine(line)) {
                Progress p2;
                p2.title = *t;
                onProgress(p2);
            } else if (isErrorLine(line)) {
                errorLine = stripAnsi(line);
            }
        },
        &cancel);

    if (rc == kCancelled) return Err{"Cancelled"};
    if (rc == kSpawnFailed) return Err{"yt-dlp was not found or could not be started"};
    if (rc != 0) return Err{errorLine.empty() ? std::string("Download failed") : errorLine};

    if (finalizeDownload(workDirFor(task), task.outputDir).empty())
        return Err{"The download finished but no output file was found"};

    Progress done;
    done.percent = 100.0;
    onProgress(done);
    return {};
}

}  // namespace nt
