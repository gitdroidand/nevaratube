#include "core/download_queue.h"

#include <algorithm>

namespace nt {

DownloadQueue::DownloadQueue(IExtractor& extractor, int maxParallel)
    : extractor_(extractor), maxParallel_(std::clamp(maxParallel, 1, kMaxWorkers)) {
    workers_.reserve(kMaxWorkers);
    for (int i = 0; i < kMaxWorkers; ++i) workers_.emplace_back([this] { workerLoop(); });
}

DownloadQueue::~DownloadQueue() {
    {
        std::lock_guard lk(mu_);
        stop_ = true;
        for (auto& e : all_) e->cancel = true;
    }
    cv_.notify_all();
    for (auto& worker : workers_) {
        if (worker.joinable()) worker.join();
    }
}

std::uint64_t DownloadQueue::enqueue(std::string url, std::string outputDir, std::string format) {
    auto e = std::make_shared<Entry>();
    std::uint64_t id = 0;
    {
        std::lock_guard lk(mu_);
        id = nextId_++;
        e->task.id = id;
        e->task.url = std::move(url);
        e->task.outputDir = std::move(outputDir);
        e->task.format = std::move(format);
        all_.push_back(e);
        pending_.push_back(e);
    }
    cv_.notify_one();
    return id;
}

void DownloadQueue::cancel(std::uint64_t id) {
    std::shared_ptr<Entry> wasPending;
    {
        std::lock_guard lk(mu_);
        for (auto& e : all_)
            if (e->task.id == id) e->cancel = true;
        for (auto it = pending_.begin(); it != pending_.end(); ++it) {
            if ((*it)->task.id == id) {
                wasPending = *it;
                pending_.erase(it);
                break;
            }
        }
    }
    if (wasPending) publish(*wasPending, [](DownloadTask& t) { t.state = TaskState::Cancelled; });
}

void DownloadQueue::setMaxParallel(int n) {
    {
        std::lock_guard lk(mu_);
        maxParallel_ = std::clamp(n, 1, kMaxWorkers);
    }
    cv_.notify_all();
}

int DownloadQueue::maxParallel() const {
    std::lock_guard lk(mu_);
    return maxParallel_;
}

std::vector<DownloadTask> DownloadQueue::snapshot() const {
    std::lock_guard lk(mu_);
    std::vector<DownloadTask> out;
    out.reserve(all_.size());
    for (const auto& e : all_) out.push_back(e->task);
    return out;
}

void DownloadQueue::setListener(Listener listener) {
    std::lock_guard lk(mu_);
    listener_ = std::move(listener);
}

void DownloadQueue::publish(Entry& e, const std::function<void(DownloadTask&)>& mutate) {
    DownloadTask copy;
    Listener l;
    {
        std::lock_guard lk(mu_);
        mutate(e.task);
        copy = e.task;
        l = listener_;
    }
    if (l) l(copy);
}

void DownloadQueue::workerLoop() {
    for (;;) {
        std::shared_ptr<Entry> e;
        {
            std::unique_lock lk(mu_);
            cv_.wait(lk, [this] {
                return stop_ || (!pending_.empty() && running_ < maxParallel_);
            });
            if (stop_ && pending_.empty()) return;
            if (pending_.empty() || (!stop_ && running_ >= maxParallel_)) continue;
            e = std::move(pending_.front());
            pending_.pop_front();
            ++running_;
        }

        if (e->cancel) {
            publish(*e, [](DownloadTask& t) { t.state = TaskState::Cancelled; });
        } else {
            publish(*e, [](DownloadTask& t) { t.state = TaskState::Running; });

            DownloadTask job;
            {
                std::lock_guard lk(mu_);
                job = e->task;
            }

            Entry* ep = e.get();
            auto onProgress = [this, ep](const Progress& p) {
                publish(*ep, [&p](DownloadTask& t) {
                    if (p.percent >= 0.0) t.progress = p.percent;
                    if (!p.speed.empty()) t.speed = p.speed;
                    if (!p.eta.empty()) t.eta = p.eta;
                    if (!p.title.empty()) t.title = p.title;
                });
            };

            auto result = extractor_.download(job, onProgress, ep->cancel);

            if (result) {
                publish(*e, [](DownloadTask& t) {
                    t.state = TaskState::Done;
                    t.progress = 100.0;
                    t.speed.clear();
                    t.eta.clear();
                });
            } else if (e->cancel) {
                publish(*e, [](DownloadTask& t) {
                    t.state = TaskState::Cancelled;
                    t.speed.clear();
                    t.eta.clear();
                });
            } else {
                const std::string msg = result.error();
                publish(*e, [msg](DownloadTask& t) {
                    t.state = TaskState::Failed;
                    t.error = msg;
                    t.speed.clear();
                    t.eta.clear();
                });
            }
        }

        {
            std::lock_guard lk(mu_);
            --running_;
        }
        cv_.notify_all();
    }
}

}  // namespace nt
