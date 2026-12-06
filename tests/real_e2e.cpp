// Integration test with the REAL yt-dlp/ffmpeg and the real platform layer.
// Skipped unless NT_REAL_URL points at a direct media URL (e.g. a local http.server).
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QDirIterator>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTimer>
#include <cstdio>

#include "app/controller.h"
#include "core/ytdlp_extractor.h"

static void pump(int ms) { QEventLoop l; QTimer::singleShot(ms, &l, &QEventLoop::quit); l.exec(); }

struct TmpPaths : nt::IPaths {
    std::string dir;
    std::string configDir() const override { return dir; }
    std::string defaultDownloadDir() const override { return dir + "/Nevara"; }
};

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const QString url = qEnvironmentVariable("NT_REAL_URL");
    if (url.isEmpty()) { std::puts("real e2e skipped (set NT_REAL_URL)"); return 0; }

    QTemporaryDir tmp;
    qputenv("XDG_CONFIG_HOME", tmp.path().toUtf8());
    app.setOrganizationName("NevaraTubeE2E");
    app.setApplicationName("real_e2e");

    auto process = nt::platform::createProcess();
    auto services = nt::platform::createServices();
    TmpPaths paths; paths.dir = tmp.path().toStdString();
    nt::YtDlpExtractor ex(*process);
    AppController ctl(ex, *process, paths, *services);

    int fails = 0;
    auto check = [&](bool c, const char* what) { if (!c) { std::printf("  FAIL %s\n", what); ++fails; } };

    QElapsedTimer t; t.start();
    while (!ctl.toolsChecked() && t.elapsed() < 15000) pump(50);
    check(!ctl.ytdlpVersion().isEmpty(), "yt-dlp found");
    check(ctl.ffmpegOk(), "ffmpeg found");

    ctl.fetchInfo(url);
    t.restart();
    while (ctl.infoState() == 1 && t.elapsed() < 30000) pump(50);
    check(ctl.infoState() == 2, "info fetched");
    std::printf("  info: '%s' %s\n", qPrintable(ctl.infoTitle()), qPrintable(ctl.infoDuration()));

    check(ctl.download(url, "mp4-720"), "enqueue mp4");
    check(ctl.download(url, "mp3"), "enqueue mp3 (same source, parallel)");
    check(ctl.download("http://127.0.0.1:9/nothing.mp4", "mp4"), "enqueue bad url");
    t.restart();
    while (ctl.activeCount() > 0 && t.elapsed() < 90000) pump(50);
    check(ctl.activeCount() == 0, "all finished");
    check(ctl.doneCount() == 2, "two succeeded");
    check(ctl.finishedCount() == 3, "three finished (one failed)");

    for (QDirIterator it(tmp.path(), QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden, QDirIterator::Subdirectories); it.hasNext();)
        std::printf("  tree: %s (%lld)\n", qPrintable(it.next().mid(tmp.path().size())), (long long)it.fileInfo().size());
    const QDir out(tmp.path() + "/Nevara");
    const QStringList files = out.entryList(QDir::Files);
    std::printf("  files: %s\n", qPrintable(files.join(", ")));
    check(files.size() == 2, "two output files, no leftovers");
    for (const QString& f : files) check(QFileInfo(out.filePath(f)).size() > 1000, "file not empty");
    check(!QFileInfo::exists(tmp.path() + "/Nevara/.nevara"), "temp dir cleaned");

    std::puts(fails ? "real e2e FAILED" : "real e2e passed");
    return fails ? 1 : 0;
}
