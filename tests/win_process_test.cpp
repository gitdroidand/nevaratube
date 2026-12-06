// Exercises the native process layer of the current OS (used under Wine for the Windows build).
#include <chrono>
#include <cstring>
#include <string>
#include <vector>
#include <cstdio>
#include <thread>
#include "platform/api/platform.h"
using namespace std::chrono_literals;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %d: %s\n", __LINE__, #c); ++fails; } } while (0)
int childMain(int argc, char** argv) {
    if (argc < 3) return 1;
    if (!std::strcmp(argv[2], "lines")) {
        std::fputs("hello world\r\n", stdout);
        std::fputs("arg with \"quotes\" and spaces\n", stdout);
        std::fputs("last-no-newline", stdout);
        std::fflush(stdout);
        return 7;
    }
    if (!std::strcmp(argv[2], "echo")) { std::puts(argv[3]); return 0; }
    if (!std::strcmp(argv[2], "sleep")) { std::this_thread::sleep_for(std::chrono::seconds(30)); return 0; }
    return 2;
}

int main(int argc, char** argv) {
    if (argc >= 3 && std::string(argv[1]) == "--child") return childMain(argc, argv);
    auto p = nt::platform::createProcess();
    const std::string self = argv[0];
    // 1) spawn failure
    CHECK(p->run("definitely-not-a-program-xyz", {}, nullptr, nullptr) == nt::kSpawnFailed);
    // 2) output lines + exit code (re-invoke ourselves in child mode)
    std::vector<std::string> lines;
    int rc = p->run(self, {"--child", "lines"}, [&](std::string_view l) { lines.emplace_back(l); }, nullptr);
    CHECK(rc == 7);
    CHECK(lines.size() == 3 && lines[0] == "hello world" && lines[1] == "arg with \"quotes\" and spaces" && lines[2] == "last-no-newline");
    // 3) unicode argument round-trip
    lines.clear();
    rc = p->run(self, {"--child", "echo", "\xd9\x81\xd8\xa7\xd8\xb1\xd8\xb3\xdb\x8c %(title)s"}, [&](std::string_view l) { lines.emplace_back(l); }, nullptr);
    CHECK(rc == 0 && lines.size() == 1 && lines[0] == "\xd9\x81\xd8\xa7\xd8\xb1\xd8\xb3\xdb\x8c %(title)s");
    // 4) cancel
    std::atomic<bool> cancel{false};
    std::thread t([&] { std::this_thread::sleep_for(400ms); cancel = true; });
    const auto t0 = std::chrono::steady_clock::now();
    rc = p->run(self, {"--child", "sleep"}, nullptr, &cancel);
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    t.join();
    CHECK(rc == nt::kCancelled);
    CHECK(ms < 4000);
    std::puts(fails ? "PROCESS TEST FAILED" : "process test passed");
    return fails ? 1 : 0;
}
