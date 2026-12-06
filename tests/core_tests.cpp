// Plain C++ tests for the Qt-free core. No framework: CHECK() counts failures.
#include <atomic>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <cstdio>
#include <algorithm>
#include <map>
#include <mutex>
#include <thread>
#include <unistd.h>

#include "core/download_queue.h"
#include "core/ytdlp_extractor.h"
#include "core/ytdlp_parse.h"

using namespace std::chrono_literals;

static int g_fail = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);        \
            ++g_fail;                                                            \
        }                                                                        \
    } while (0)

template <class F>
static bool waitFor(F&& f, std::chrono::milliseconds timeout = 5000ms) {
    const auto end = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < end) {
        if (f()) return true;
        std::this_thread::sleep_for(5ms);
    }
    return f();
}

// ---------- fakes ----------
struct FakeProcess : nt::IProcess {
    std::vector<std::string> lines;
    int code = 0;
    std::function<void(const std::vector<std::string>&)> onRun;   // lets a test create "output" files
    std::string lastProgram;
    std::vector<std::string> lastArgs;
    int run(const std::string& program, const std::vector<std::string>& args,
            const LineHandler& onLine, const std::atomic<bool>*) override {
        lastProgram = program;
        lastArgs = args;
        if (onRun) onRun(args);
        for (auto& l : lines) onLine(l);
        return code;
    }
};

struct FakeExtractor : nt::IExtractor {
    std::atomic<int> current{0}, maxSeen{0};
    int stepsMs = 80;
    std::expected<nt::VideoInfo, std::string> fetchInfo(std::string_view) override {
        return nt::VideoInfo{"t", "1:00", "u"};
    }
    std::expected<void, std::string> download(const nt::DownloadTask& t, const nt::ProgressFn& cb,
                                              const std::atomic<bool>& cancel) override {
        const int now = ++current;
        int prev = maxSeen.load();
        while (now > prev && !maxSeen.compare_exchange_weak(prev, now)) {}
        struct Dec { std::atomic<int>& c; ~Dec() { --c; } } dec{current};
        nt::Progress title; title.title = "Title of " + t.url; cb(title);
        for (int i = 1; i <= 4; ++i) {
            if (cancel) return std::unexpected(std::string("Cancelled"));
            std::this_thread::sleep_for(std::chrono::milliseconds(stepsMs / 4));
            nt::Progress p; p.percent = i * 25.0; p.speed = "1MiB/s"; p.eta = "00:01"; cb(p);
        }
        if (t.url.find("fail") != std::string::npos) return std::unexpected(std::string("boom"));
        return {};
    }
};

struct Recorder {
    std::mutex m;
    std::map<std::uint64_t, nt::DownloadTask> last;
    std::vector<nt::TaskState> history;
    void attach(nt::DownloadQueue& q) {
        q.setListener([this](const nt::DownloadTask& t) {
            std::lock_guard lk(m);
            last[t.id] = t;
            history.push_back(t.state);
        });
    }
    nt::TaskState state(std::uint64_t id) {
        std::lock_guard lk(m);
        auto it = last.find(id);
        return it == last.end() ? nt::TaskState::Queued : it->second.state;
    }
    nt::DownloadTask get(std::uint64_t id) {
        std::lock_guard lk(m);
        return last[id];
    }
};

// ---------- tests ----------
static void testParsing() {
    std::puts("parsing");
    auto p = nt::parseProgressLine("NT_P  45.3%|1.20MiB/s|00:12");
    CHECK(p && p->percent > 45.2 && p->percent < 45.4);
    CHECK(p && p->speed == "1.20MiB/s" && p->eta == "00:12");

    auto u = nt::parseProgressLine("NT_P N/A|Unknown B/s|Unknown");
    CHECK(u && u->percent < 0 && u->speed.empty() && u->eta.empty());

    auto a = nt::parseProgressLine("\x1b[0;94mNT_P  7.0%\x1b[0m|1KiB/s|00:01");
    CHECK(a && a->percent == 7.0);

    auto over = nt::parseProgressLine("NT_P 100.0%|||");
    CHECK(over && over->percent == 100.0);

    CHECK(!nt::parseProgressLine("[download] 50%"));
    CHECK(nt::parseTitleLine("NT_T My Video") == std::string("My Video"));
    CHECK(!nt::parseTitleLine("NT_T "));
    CHECK(nt::parseTitleLine("NT_T \xd9\x81\xd8\xa7\xd8\xb1\xd8\xb3\xd9\x8a") .has_value());

    auto info = nt::parseInfoLine("Title\t3:21\thttps://x/t.jpg");
    CHECK(info && info->title == "Title" && info->duration == "3:21" && info->thumbnail == "https://x/t.jpg");
    CHECK(!nt::parseInfoLine("garbage"));
    auto na = nt::parseInfoLine("T\tNA\tNA");
    CHECK(na && na->duration.empty() && na->thumbnail.empty());
    CHECK(nt::isErrorLine("ERROR: nope"));
    CHECK(!nt::isErrorLine("WARNING: nope"));
}

static bool has(const std::vector<std::string>& v, const std::string& s) {
    return std::find(v.begin(), v.end(), s) != v.end();
}

static void testArgs() {
    std::puts("arguments");
    nt::DownloadTask t;
    t.url = "https://youtu.be/x";
    t.outputDir = "/tmp/o";

    t.format = "mp3";
    auto a = nt::buildDownloadArgs(t);
    CHECK(has(a, "-x") && has(a, "mp3") && a.back() == t.url);
    CHECK(has(a, "/tmp/o/.nevara/mp3") && !has(a, "/tmp/o"));
    CHECK(has(a, "--no-playlist") && has(a, "--newline"));

    t.format = "mp4-720";
    a = nt::buildDownloadArgs(t);
    CHECK(has(a, "bv*[height<=720]+ba/b[height<=720]/b") && has(a, "--merge-output-format"));

    t.format = "mp4";
    a = nt::buildDownloadArgs(t);
    CHECK(has(a, "bv*+ba/b"));

    t.format = "m4a";
    a = nt::buildDownloadArgs(t);
    CHECK(has(a, "ba[ext=m4a]/ba"));

    auto info = nt::buildInfoArgs("https://x");
    CHECK(info.back() == "https://x" && has(info, "--skip-download"));
}

static void testExtractorWithFakeProcess() {
    std::puts("extractor");
    FakeProcess proc;
    nt::YtDlpExtractor ex(proc);

    proc.lines = {"Some Title\t10:00\thttps://t/x.jpg"};
    auto info = ex.fetchInfo("https://youtu.be/abc");
    CHECK(info && info->title == "Some Title" && proc.lastProgram == "yt-dlp");

    proc.code = 1;
    proc.lines = {"ERROR: [youtube] abc: Video unavailable"};
    auto bad = ex.fetchInfo("https://youtu.be/abc");
    CHECK(!bad && bad.error().find("unavailable") != std::string::npos);

    proc.code = nt::kSpawnFailed;
    bad = ex.fetchInfo("u");
    CHECK(!bad && bad.error().find("yt-dlp") != std::string::npos);

    proc.code = 0;
    proc.lines = {"NT_T Hello", "NT_P  10.0%|1MiB/s|00:09", "noise", "NT_P  60.0%|2MiB/s|00:03"};
    std::vector<nt::Progress> seen;
    std::atomic<bool> cancel{false};
    const std::filesystem::path outRoot = std::filesystem::temp_directory_path() / ("nt_ext_" + std::to_string(::getpid()));
    std::filesystem::remove_all(outRoot);
    nt::DownloadTask t; t.url = "u"; t.format = "mp4"; t.outputDir = outRoot.string();
    proc.onRun = [&](const std::vector<std::string>&) {
        std::filesystem::create_directories(nt::workDirFor(t));
        std::ofstream(std::filesystem::path(nt::workDirFor(t)) / "video.mp4") << "data";
    };
    auto r = ex.download(t, [&](const nt::Progress& p) { seen.push_back(p); }, cancel);
    CHECK(r.has_value());
    CHECK(std::filesystem::exists(outRoot / "video.mp4"));      // finalized into the output dir
    CHECK(!std::filesystem::exists(outRoot / ".nevara"));
    CHECK(seen.size() == 4);
    CHECK(seen.size() == 4 && seen[0].title == "Hello" && seen[2].percent == 60.0 && seen.back().percent == 100.0);

    proc.onRun = nullptr;
    proc.code = 0;
    r = ex.download(t, [](const nt::Progress&) {}, cancel);   // exit 0 but nothing produced
    CHECK(!r && r.error().find("no output") != std::string::npos);
    std::filesystem::remove_all(outRoot);

    proc.code = nt::kCancelled;
    r = ex.download(t, [](const nt::Progress&) {}, cancel);
    CHECK(!r && r.error() == "Cancelled");

    proc.code = 1;
    proc.lines = {"ERROR: HTTP Error 403"};
    r = ex.download(t, [](const nt::Progress&) {}, cancel);
    CHECK(!r && r.error().find("403") != std::string::npos);
}

static void testFinalize() {
    std::puts("finalize");
    namespace fs = std::filesystem;
    const fs::path root = fs::temp_directory_path() / ("nt_fin_" + std::to_string(::getpid()));
    fs::remove_all(root);
    nt::DownloadTask t; t.outputDir = (root / "out").string(); t.format = "mp3";
    const fs::path work = nt::workDirFor(t);
    fs::create_directories(work);
    fs::create_directories(root / "out");
    auto touch = [](const fs::path& p, const char* c) { std::ofstream(p) << c; };
    touch(root / "out" / "song.mp3", "OLD");          // user's existing file must survive
    touch(work / "song.mp3", "NEW");
    touch(work / "video.mp4.part", "partial");        // partials are ignored
    auto moved = nt::finalizeDownload(work.string(), t.outputDir);
    CHECK(moved.size() == 1);
    CHECK(fs::exists(root / "out" / "song.mp3") && fs::exists(root / "out" / "song (1).mp3"));
    std::ifstream f(root / "out" / "song.mp3"); std::string c; f >> c;
    CHECK(c == "OLD");
    CHECK(fs::exists(work));                           // not empty (.part left), so kept for resume
    fs::remove(work / "video.mp4.part");
    CHECK(nt::finalizeDownload(work.string(), t.outputDir).empty());
    CHECK(!fs::exists(work) && !fs::exists(root / "out" / ".nevara"));
    fs::remove_all(root);
}

static void testQueueBasics() {
    std::puts("queue: lifecycle");
    FakeExtractor ex;
    nt::DownloadQueue q(ex, 2);
    Recorder rec; rec.attach(q);
    const auto a = q.enqueue("https://ok/a", "/o", "mp4");
    const auto b = q.enqueue("https://fail/b", "/o", "mp3");
    CHECK(waitFor([&] { return rec.state(a) == nt::TaskState::Done && rec.state(b) == nt::TaskState::Failed; }));
    CHECK(rec.get(a).progress == 100.0 && rec.get(a).title == "Title of https://ok/a");
    CHECK(rec.get(b).error == "boom");
    CHECK(q.snapshot().size() == 2);
}

static void testQueueParallelLimit() {
    std::puts("queue: parallel limit");
    FakeExtractor ex; ex.stepsMs = 120;
    nt::DownloadQueue q(ex, 2);
    Recorder rec; rec.attach(q);
    std::vector<std::uint64_t> ids;
    for (int i = 0; i < 6; ++i) ids.push_back(q.enqueue("https://ok/" + std::to_string(i), "/o", "mp4"));
    CHECK(waitFor([&] { for (auto id : ids) if (rec.state(id) != nt::TaskState::Done) return false; return true; }, 10000ms));
    CHECK(ex.maxSeen.load() == 2);

    q.setMaxParallel(4);
    CHECK(q.maxParallel() == 4);
    ex.maxSeen = 0;
    ids.clear();
    for (int i = 0; i < 8; ++i) ids.push_back(q.enqueue("https://ok/x" + std::to_string(i), "/o", "mp4"));
    CHECK(waitFor([&] { for (auto id : ids) if (rec.state(id) != nt::TaskState::Done) return false; return true; }, 10000ms));
    CHECK(ex.maxSeen.load() == 4);
}

static void testQueueCancel() {
    std::puts("queue: cancel");
    FakeExtractor ex; ex.stepsMs = 400;
    nt::DownloadQueue q(ex, 1);
    Recorder rec; rec.attach(q);
    const auto running = q.enqueue("https://ok/1", "/o", "mp4");
    const auto waiting = q.enqueue("https://ok/2", "/o", "mp4");
    CHECK(waitFor([&] { return rec.state(running) == nt::TaskState::Running; }));
    q.cancel(waiting);   // pending: must flip immediately, without waiting for a slot
    CHECK(rec.state(waiting) == nt::TaskState::Cancelled);
    q.cancel(running);
    CHECK(waitFor([&] { return rec.state(running) == nt::TaskState::Cancelled; }));
    const auto next = q.enqueue("https://ok/3", "/o", "mp4");
    CHECK(waitFor([&] { return rec.state(next) == nt::TaskState::Done; }));
}

static void testQueueShutdownWhileBusy() {
    std::puts("queue: shutdown while busy");
    FakeExtractor ex; ex.stepsMs = 5000;
    const auto t0 = std::chrono::steady_clock::now();
    {
        nt::DownloadQueue q(ex, 2);
        for (int i = 0; i < 5; ++i) q.enqueue("https://ok/" + std::to_string(i), "/o", "mp4");
        std::this_thread::sleep_for(100ms);
    }
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    CHECK(ms < 2500);
}

int main() {
    testParsing();
    testArgs();
    testExtractorWithFakeProcess();
    testFinalize();
    testQueueBasics();
    testQueueParallelLimit();
    testQueueCancel();
    testQueueShutdownWhileBusy();
    if (g_fail) { std::printf("\n%d check(s) FAILED\n", g_fail); return 1; }
    std::puts("\nall core tests passed");
    return 0;
}
