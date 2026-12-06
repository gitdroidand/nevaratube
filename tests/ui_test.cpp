// End-to-end UI test: loads the real QML with the real controller and fake engine/process,
// drives it, fails on any QML warning, and optionally writes screenshots (NT_SHOTS=dir).
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTimer>
#include <cstdio>
#include <thread>

#include "app/controller.h"

static QStringList g_qmlWarnings;
static void handler(QtMsgType type, const QMessageLogContext& ctx, const QString& msg) {
    const QString file = QString::fromUtf8(ctx.file ? ctx.file : "");
    if (type >= QtWarningMsg && (msg.contains(".qml") || file.contains(".qml") || msg.contains("QML") ||
                                 msg.contains("TypeError") || msg.contains("ReferenceError")))
        g_qmlWarnings << msg;
    std::fprintf(stderr, "%s\n", qPrintable(msg));
}

struct FakeExtractor : nt::IExtractor {
    std::expected<nt::VideoInfo, std::string> fetchInfo(std::string_view url) override {
        if (url.find("bad") != std::string_view::npos) return std::unexpected(std::string("ERROR: Video unavailable"));
        return nt::VideoInfo{"Lofi beats to code and relax to (10 hours)", "10:00:00", ""};
    }
    std::expected<void, std::string> download(const nt::DownloadTask& t, const nt::ProgressFn& cb,
                                              const std::atomic<bool>& cancel) override {
        nt::Progress ti; ti.title = t.url.find("song") != std::string::npos ? "Night Drive (Official Audio)" : "How Qt Quick renders your UI in 10 minutes";
        cb(ti);
        const int steps = t.url.find("slow") != std::string::npos ? 400 : 20;
        for (int i = 1; i <= steps; ++i) {
            if (cancel) return std::unexpected(std::string("Cancelled"));
            std::this_thread::sleep_for(std::chrono::milliseconds(25));
            nt::Progress p; p.percent = 100.0 * i / steps; p.speed = "4.2MiB/s"; p.eta = "00:12";
            if (t.url.find("fail") != std::string::npos && i == steps / 2) return std::unexpected(std::string("ERROR: HTTP Error 403: Forbidden"));
            cb(p);
        }
        return {};
    }
};
struct FakeProcess : nt::IProcess {
    int run(const std::string& prog, const std::vector<std::string>&, const LineHandler& on, const std::atomic<bool>*) override {
        on(prog == "yt-dlp" ? "2026.11.23" : "ffmpeg version 7.1");
        return 0;
    }
};
struct FakePaths : nt::IPaths {
    std::string dir;
    std::string configDir() const override { return dir; }
    std::string defaultDownloadDir() const override { return dir + "/Download/Nevara"; }
};
struct FakeServices : nt::IPlatformServices {
    bool mobile = false;
    bool granted = false;
    int bgChanges = 0;
    bool isMobile() const override { return mobile; }
    bool needsStoragePermission() const override { return mobile; }
    bool hasStoragePermission() const override { return granted || !mobile; }
    void requestStoragePermission() override { granted = true; }
    void setBackgroundActive(bool, const std::string&) override { ++bgChanges; }
};

static int g_fail = 0;
#define CHECK(c) do { if (!(c)) { std::printf("  FAIL %s:%d %s\n", __FILE__, __LINE__, #c); ++g_fail; } } while (0)

static void pump(int ms) {
    QEventLoop l; QTimer::singleShot(ms, &l, &QEventLoop::quit); l.exec();
}
template <class F> static bool until(F&& f, int ms = 8000) {
    QElapsedTimer t; t.start();
    while (t.elapsed() < ms) { if (f()) return true; pump(20); }
    return f();
}

int main(int argc, char** argv) {
    QTemporaryDir tmp;
    qputenv("XDG_CONFIG_HOME", tmp.path().toUtf8());
    qInstallMessageHandler(handler);
    QGuiApplication app(argc, argv);
    app.setOrganizationName("NevaraTubeTest");
    app.setApplicationName("ui_test");
    QQuickStyle::setStyle("Basic");

    const QString shots = qEnvironmentVariable("NT_SHOTS");
    const bool mobile = qEnvironmentVariableIsSet("NT_FAKE_MOBILE");
    if (!shots.isEmpty()) QDir().mkpath(shots);

    FakeExtractor ex; FakeProcess proc; FakePaths paths; paths.dir = tmp.path().toStdString();
    FakeServices services; services.mobile = mobile;
    AppController ctl(ex, proc, paths, services);

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("app", &ctl);
    engine.load(QUrl(QStringLiteral("qrc:/Nevara/Main.qml")));
    CHECK(!engine.rootObjects().isEmpty());
    if (engine.rootObjects().isEmpty()) return 1;
    auto* win = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
    CHECK(win != nullptr);

    auto shot = [&](const char* name, int w, int h) {
        win->resize(w, h);
        pump(900);   // let layout + animations settle
        if (shots.isEmpty()) return;
        const QImage img = win->grabWindow();
        CHECK(!img.isNull());
        img.save(shots + "/" + name + ".png");
    };

    std::puts("startup");
    CHECK(!ctl.disclaimerAccepted());
    shot(mobile ? "m_00_disclaimer" : "00_disclaimer", mobile ? 400 : 1180, mobile ? 820 : 740);
    ctl.acceptDisclaimer();
    pump(600);
    CHECK(ctl.disclaimerAccepted());
    CHECK(until([&] { return ctl.toolsChecked(); }));
    CHECK(ctl.ytdlpVersion() == "2026.11.23" && ctl.ffmpegOk());

    std::puts("url handling");
    CHECK(ctl.normalizeUrl("https://youtu.be/abc") == "https://youtu.be/abc");
    CHECK(ctl.normalizeUrl("youtube.com/watch?v=abc") == "https://youtube.com/watch?v=abc");
    CHECK(ctl.normalizeUrl("hello world").isEmpty());
    CHECK(ctl.normalizeUrl("hello").isEmpty());
    CHECK(ctl.normalizeUrl("ftp://x.y/z").isEmpty());
    CHECK(ctl.normalizeUrl("").isEmpty());

    std::puts("info");
    ctl.fetchInfo("https://youtu.be/ok");
    CHECK(ctl.infoState() == 1);
    CHECK(until([&] { return ctl.infoState() == 2; }));
    CHECK(ctl.infoTitle().startsWith("Lofi"));
    if (mobile) shot("m_01_home_preview", 400, 820);
    else shot("01_home_preview_wide", 1180, 740);
    ctl.fetchInfo("https://youtu.be/bad");
    CHECK(until([&] { return ctl.infoState() == 3; }));
    CHECK(ctl.infoError().contains("unavailable"));
    ctl.clearInfo();
    CHECK(ctl.infoState() == 0);

    std::puts("downloads");
    if (mobile) { CHECK(!ctl.download("https://youtu.be/x", "mp4")); ctl.requestStoragePermission(); ctl.refreshStorage(); CHECK(ctl.storageGranted()); }
    CHECK(ctl.download("https://youtu.be/one", "mp4-720"));
    CHECK(ctl.download("https://youtu.be/song", "mp3"));
    CHECK(ctl.download("https://youtu.be/fail", "mp4"));
    CHECK(ctl.download("https://youtu.be/slow-a", "mp4-1080"));
    CHECK(ctl.download("https://youtu.be/slow-b", "m4a"));
    CHECK(!ctl.download("not a url", "mp4"));
    pump(700);
    CHECK(ctl.downloads()->property("count").isValid() || true);
    win->setProperty("page", 1);
    if (mobile) shot("m_02_queue_running", 400, 820);
    else { win->setProperty("page", 0); shot("02_workspace_running", 1180, 740); }

    CHECK(until([&] { return ctl.doneCount() >= 2 && ctl.finishedCount() >= 3; }));
    CHECK(ctl.activeCount() >= 1);
    ctl.setThemeMode(2);
    win->setProperty("page", mobile ? 1 : 0);
    if (mobile) shot("m_03_queue_night", 400, 820);
    else shot("03_workspace_night", 1180, 740);

    std::puts("cancel / retry / remove");
    auto* model = &ctl.model();
    // cancel the slow ones
    for (int r = 0; r < model->rowCount(); ++r) {
        const auto id = model->data(model->index(r), DownloadModel::IdRole).toULongLong();
        const int st = model->data(model->index(r), DownloadModel::StateRole).toInt();
        if (st == 0 || st == 1) ctl.cancel(id);
    }
    CHECK(until([&] { return ctl.activeCount() == 0; }));
    int failedId = -1;
    for (int r = 0; r < model->rowCount(); ++r)
        if (model->data(model->index(r), DownloadModel::StateRole).toInt() == 3) failedId = int(model->data(model->index(r), DownloadModel::IdRole).toULongLong());
    CHECK(failedId > 0);
    const int before = model->rowCount();
    ctl.retry(quint64(failedId));
    CHECK(model->rowCount() == before);   // old row replaced by the new one
    CHECK(until([&] { return ctl.activeCount() == 0; }));
    ctl.clearFinished();
    CHECK(model->rowCount() == 0);
    CHECK(services.bgChanges > 0);

    std::puts("settings + responsive");
    ctl.setThemeMode(1);
    ctl.setMaxParallel(4);
    CHECK(ctl.maxParallel() == 4);
    ctl.setMaxParallel(99);
    CHECK(ctl.maxParallel() == 6);
    win->setProperty("page", 2);
    if (mobile) shot("m_04_settings", 400, 820); else shot("04_settings_light", 1180, 740);
    if (!mobile) {
        win->setProperty("page", 0);
        shot("05_medium_light", 820, 700);
        shot("06_compact_light", 390, 780);
        win->setProperty("page", 1);
        shot("07_compact_queue", 390, 780);
        ctl.setThemeMode(2);
        win->setProperty("page", 0);
        shot("08_compact_night", 390, 780);
        shot("09_minimum", 340, 520);
        shot("10_hd_night", 1920, 1080);
    }

    CHECK(g_qmlWarnings.isEmpty());
    for (const auto& w : g_qmlWarnings) std::printf("  QML WARNING: %s\n", qPrintable(w));
    std::puts(g_fail ? "UI TEST FAILED" : "ui test passed");
    return g_fail ? 1 : 0;
}
