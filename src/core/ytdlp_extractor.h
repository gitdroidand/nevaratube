#pragma once
#include "core/extractor.h"
#include "platform/api/process.h"

namespace nt {

class YtDlpExtractor final : public IExtractor {
public:
    // proc must allow run() calls from several threads (implementations are stateless per call).
    explicit YtDlpExtractor(IProcess& proc) : proc_(proc) {}

    std::expected<VideoInfo, std::string> fetchInfo(std::string_view url) override;
    std::expected<void, std::string> download(const DownloadTask& task,
                                              const ProgressFn& onProgress,
                                              const std::atomic<bool>& cancel) override;

private:
    IProcess& proc_;
};

}  // namespace nt
