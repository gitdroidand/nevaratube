#pragma once
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/download_task.h"
#include "core/extractor.h"

namespace nt {

std::string stripAnsi(std::string_view s);
std::optional<Progress> parseProgressLine(std::string_view line);
std::optional<std::string> parseTitleLine(std::string_view line);
std::optional<VideoInfo> parseInfoLine(std::string_view line);
bool isErrorLine(std::string_view line);

std::vector<std::string> buildInfoArgs(std::string_view url);
std::vector<std::string> buildDownloadArgs(const DownloadTask& task);

}  // namespace nt

namespace nt {

// Every task works inside its own scratch directory so tools can never touch (or delete)
// files the user already has: <outputDir>/.nevara/<format>
std::string workDirFor(const DownloadTask& task);

// Moves finished files from workDir into outputDir (never overwriting: "name (1).ext"),
// ignores partial files, removes the scratch directory when it is empty.
// Returns the final paths of the moved files.
std::vector<std::string> finalizeDownload(const std::string& workDir, const std::string& outputDir);

}  // namespace nt
