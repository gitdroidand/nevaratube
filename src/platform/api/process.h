#pragma once
#include <atomic>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace nt {

inline constexpr int kSpawnFailed = -1;
inline constexpr int kCancelled = -2;

// Runs an external program and streams its combined output line by line.
class IProcess {
public:
    using LineHandler = std::function<void(std::string_view)>;

    virtual ~IProcess() = default;

    // Blocking. Returns exit code, kSpawnFailed, or kCancelled (cancel flag set, child killed).
    virtual int run(const std::string& program,
                    const std::vector<std::string>& args,
                    const LineHandler& onLine,
                    const std::atomic<bool>* cancel) = 0;
};

}  // namespace nt
