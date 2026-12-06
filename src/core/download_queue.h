#pragma once
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "core/download_task.h"
#include "core/extractor.h"

namespace nt {

// Download queue with a runtime-adjustable parallelism limit.
// The listener is invoked from worker threads (or the caller's thread for pending cancels).
class DownloadQueue {
public:
    using Listener = std::function<void(const DownloadTask&)>;
    static constexpr int kMaxWorkers = 8;

    explicit DownloadQueue(IExtractor& extractor, int maxParallel = 2);
    ~DownloadQueue();
    DownloadQueue(const DownloadQueue&) = delete;
    DownloadQueue& operator=(const DownloadQueue&) = delete;

    std::uint64_t enqueue(std::string url, std::string outputDir, std::string format);
    void cancel(std::uint64_t id);
    void setMaxParallel(int n);
    int maxParallel() const;
    std::vector<DownloadTask> snapshot() const;
    void setListener(Listener listener);

private:
    struct Entry {
        DownloadTask task;
        std::atomic<bool> cancel{false};
    };

    void workerLoop();
    void publish(Entry& e, const std::function<void(DownloadTask&)>& mutate);

    IExtractor& extractor_;
    mutable std::mutex mu_;
    std::condition_variable cv_;
    std::deque<std::shared_ptr<Entry>> pending_;
    std::vector<std::shared_ptr<Entry>> all_;
    Listener listener_;
    std::uint64_t nextId_ = 1;
    int maxParallel_ = 2;
    int running_ = 0;
    bool stop_ = false;
    // Declared last so it is destroyed (joined) first.
    std::vector<std::jthread> workers_;
};

}  // namespace nt
