#include <cerrno>
#include <cstddef>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "platform/api/platform.h"

extern char** environ;

namespace nt::platform {
namespace {

class PosixProcess final : public IProcess {
public:
    int run(const std::string& program,
            const std::vector<std::string>& args,
            const LineHandler& onLine,
            const std::atomic<bool>* cancel) override {
        int fds[2];
        if (pipe2(fds, O_CLOEXEC) != 0) return kSpawnFailed;

        std::vector<char*> argv;
        argv.push_back(const_cast<char*>(program.c_str()));
        for (const auto& a : args) argv.push_back(const_cast<char*>(a.c_str()));
        argv.push_back(nullptr);

        posix_spawn_file_actions_t actions;
        posix_spawn_file_actions_init(&actions);
        posix_spawn_file_actions_adddup2(&actions, fds[1], STDOUT_FILENO);
        posix_spawn_file_actions_adddup2(&actions, fds[1], STDERR_FILENO);

        pid_t pid = 0;
        const int rc = posix_spawnp(&pid, program.c_str(), &actions, nullptr, argv.data(), environ);
        posix_spawn_file_actions_destroy(&actions);
        close(fds[1]);

        if (rc != 0) {
            close(fds[0]);
            return kSpawnFailed;
        }

        std::string buffer;
        char chunk[4096];
        bool killed = false;

        for (;;) {
            if (cancel && cancel->load() && !killed) {
                kill(pid, SIGTERM);
                killed = true;
            }
            pollfd pfd{fds[0], POLLIN, 0};
            if (poll(&pfd, 1, 100) <= 0) continue;

            const ssize_t n = read(fds[0], chunk, sizeof chunk);
            if (n <= 0) break;
            buffer.append(chunk, static_cast<std::size_t>(n));

            std::size_t pos;
            while ((pos = buffer.find('\n')) != std::string::npos) {
                if (onLine) onLine(std::string_view(buffer).substr(0, pos));
                buffer.erase(0, pos + 1);
            }
        }
        if (!buffer.empty() && onLine) onLine(buffer);
        close(fds[0]);

        int status = 0;
        while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
        }
        if (killed) return kCancelled;
        if (WIFEXITED(status)) return WEXITSTATUS(status);
        return kSpawnFailed;
    }
};

}  // namespace

std::unique_ptr<IProcess> createProcess() { return std::make_unique<PosixProcess>(); }

}  // namespace nt::platform
