#include "app/controller.h"

#include <QDesktopServices>
#include <QDir>
#include <QRegularExpression>
#include <QtConcurrent>
#include <algorithm>

#include "core/version.h"

#ifdef Q_OS_ANDROID
#include <jni.h>
#include "platform/impl/android/jni_bridge.h"
#endif

AppController::AppController(nt::IExtractor& extractor, nt::IProcess& process, nt::IPaths& paths,
                             nt::IPlatformServices& services, QObject* parent)
    : QObject(parent),
      extractor_(extractor),
      process_(process),
      paths_(paths),
      services_(services),
      queue_(extractor, 2) {
    themeMode_ = std::clamp(settings_.value("ui/themeMode", 0).toInt(), 0, 2);
    maxParallel_ = std::clamp(settings_.value("downloads/maxParallel", 2).toInt(), 1, 6);
    disclaimerAccepted_ = settings_.value("legal/accepted", false).toBool();

    const QString defaultDir = QString::fromStdString(paths_.defaultDownloadDir());
    // On mobile the folder is fixed (Download/Nevara); on desktop the user may change it.
    downloadDir_ = services_.isMobile() ? defaultDir
                                        : settings_.value("downloads/dir", defaultDir).toString();
    if (downloadDir_.isEmpty()) downloadDir_ = defaultDir;

    storageGranted_ = services_.hasStoragePermission();
    queue_.setMaxParallel(maxParallel_);

    connect(&model_, &DownloadModel::countsChanged, this, [this] {
        emit countsChanged();
        updateBackgroundState();
    });

    queue_.setListener([this](const nt::DownloadTask& t) {
        QMetaObject::invokeMethod(this, [this, t] { onTaskUpdated(t); }, Qt::QueuedConnection);
    });

    checkTools();
}

QString AppController::version() const { return QString::fromLatin1(nt::kVersion); }

void AppController::setThemeMode(int m) {
    m = std::clamp(m, 0, 2);
    if (m == themeMode_) return;
    themeMode_ = m;
    settings_.setValue("ui/themeMode", m);
    emit themeModeChanged();
}

void AppController::setMaxParallel(int n) {
    n = std::clamp(n, 1, 6);
    if (n == maxParallel_) return;
    maxParallel_ = n;
    settings_.setValue("downloads/maxParallel", n);
    queue_.setMaxParallel(n);
    emit maxParallelChanged();
}

QString AppController::normalizeUrl(const QString& text) const {
    QString t = text.trimmed();
    if (t.isEmpty() || t.contains(QRegularExpression("\\s"))) return {};
    if (!t.contains("://")) {
        // Accept pasted "youtube.com/watch?v=..." without scheme.
        if (!t.contains('.')) return {};
        t.prepend("https://");
    }
    const QUrl u(t, QUrl::StrictMode);
    if (!u.isValid()) return {};
    if (u.scheme() != "http" && u.scheme() != "https") return {};
    if (u.host().isEmpty()) return {};
    return u.toString();
}

void AppController::fetchInfo(const QString& url) {
    const QString norm = normalizeUrl(url);
    if (norm.isEmpty()) {
        clearInfo();
        return;
    }
    const int gen = ++infoGeneration_;
    infoState_ = 1;
    infoUrl_ = norm;
    infoError_.clear();
    emit infoChanged();

    (void)QtConcurrent::run([this, norm, gen] {
        auto result = extractor_.fetchInfo(norm.toStdString());
        QMetaObject::invokeMethod(this, [this, gen, result = std::move(result)] {
            if (gen != infoGeneration_.load()) return;  // superseded by a newer request
            if (result) {
                infoState_ = 2;
                infoTitle_ = QString::fromStdString(result->title);
                infoDuration_ = QString::fromStdString(result->duration);
                infoThumb_ = QString::fromStdString(result->thumbnail);
                infoError_.clear();
            } else {
                infoState_ = 3;
                infoTitle_.clear();
                infoDuration_.clear();
                infoThumb_.clear();
                infoError_ = QString::fromStdString(result.error());
            }
            emit infoChanged();
        }, Qt::QueuedConnection);
    });
}

void AppController::clearInfo() {
    ++infoGeneration_;
    if (infoState_ == 0) return;
    infoState_ = 0;
    infoTitle_.clear();
    infoDuration_.clear();
    infoThumb_.clear();
    infoError_.clear();
    infoUrl_.clear();
    emit infoChanged();
}

bool AppController::ensureDownloadDir() {
    return QDir().mkpath(downloadDir_);
}

bool AppController::download(const QString& url, const QString& formatKey) {
    const QString norm = normalizeUrl(url);
    if (norm.isEmpty()) {
        emit toast(tr("That doesn't look like a valid link"), "error");
        return false;
    }
    if (needsStoragePermission() && !storageGranted_) {
        emit toast(tr("Storage permission is needed to save files"), "error");
        return false;
    }
    if (!ensureDownloadDir()) {
        emit toast(tr("Can't create the download folder"), "error");
        return false;
    }

    const std::string fmt = formatKey.isEmpty() ? "mp4" : formatKey.toStdString();
    const auto id = queue_.enqueue(norm.toStdString(), downloadDir_.toStdString(), fmt);

    nt::DownloadTask t;
    t.id = id;
    t.url = norm.toStdString();
    t.format = fmt;
    model_.add(t, norm == infoUrl_ && infoState_ == 2 ? infoTitle_ : QString());
    emit toast(tr("Added to queue"), "success");
    return true;
}

void AppController::cancel(quint64 id) { queue_.cancel(id); }

void AppController::retry(quint64 id) {
    const auto item = model_.find(id);
    if (!item) return;
    const QString url = item->url, fmt = item->format;
    model_.remove(id);
    download(url, fmt);
}

void AppController::remove(quint64 id) {
    queue_.cancel(id);  // no-op for finished tasks; stops running ones
    model_.remove(id);
}

void AppController::clearFinished() { model_.clearFinished(); }

void AppController::acceptDisclaimer() {
    disclaimerAccepted_ = true;
    settings_.setValue("legal/accepted", true);
    emit disclaimerAcceptedChanged();
}

void AppController::setDownloadDirFromUrl(const QUrl& folder) {
    const QString path = folder.isLocalFile() ? folder.toLocalFile() : folder.toString();
    if (path.isEmpty() || services_.isMobile()) return;
    downloadDir_ = QDir::toNativeSeparators(path);
    settings_.setValue("downloads/dir", downloadDir_);
    emit downloadDirChanged();
}

void AppController::openDownloadFolder() {
    ensureDownloadDir();
    QDesktopServices::openUrl(QUrl::fromLocalFile(downloadDir_));
}

void AppController::checkTools() {
    (void)QtConcurrent::run([this] {
        QString ytdlp;
        const int rc1 = process_.run("yt-dlp", {"--version"},
            [&](std::string_view line) { if (ytdlp.isEmpty()) ytdlp = QString::fromUtf8(line.data(), static_cast<qsizetype>(line.size())).trimmed(); },
            nullptr);
        bool ffmpeg = false;
        const int rc2 = process_.run("ffmpeg", {"-version"},
            [&](std::string_view line) { if (line.starts_with("ffmpeg version")) ffmpeg = true; },
            nullptr);
        const bool ytOk = rc1 == 0 && !ytdlp.isEmpty();
        QMetaObject::invokeMethod(this, [this, ytOk, ytdlp, ffmpeg, rc2] {
            ytdlpVersion_ = ytOk ? ytdlp : QString();
            ffmpegOk_ = ffmpeg && rc2 == 0;
            toolsChecked_ = true;
            emit toolsChanged();
        }, Qt::QueuedConnection);
    });
}

void AppController::requestStoragePermission() { services_.requestStoragePermission(); }


void AppController::importCookies() {
#ifdef Q_OS_ANDROID
    if (!nt::android::ready()) {
        emit toast(tr("Android bridge is not ready"), "error");
        return;
    }
    nt::android::ScopedEnv scoped;
    if (!scoped) return;
    JNIEnv* env = scoped.get();
    jmethodID method = env->GetStaticMethodID(nt::android::bridgeClass(), "openCookiesPicker", "()V");
    if (method) env->CallStaticVoidMethod(nt::android::bridgeClass(), method);
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        emit toast(tr("Could not open the file picker"), "error");
        return;
    }
    emit toast(tr("Select a Netscape cookies.txt file"), "info");
#else
    emit toast(tr("Cookie import is currently available on Android"), "info");
#endif
}

void AppController::removeCookies() {
#ifdef Q_OS_ANDROID
    if (!nt::android::ready()) return;
    nt::android::ScopedEnv scoped;
    if (!scoped) return;
    JNIEnv* env = scoped.get();
    jmethodID method = env->GetStaticMethodID(nt::android::bridgeClass(), "removeCookies", "()Z");
    if (!method) return;
    const jboolean removed = env->CallStaticBooleanMethod(nt::android::bridgeClass(), method);
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        emit toast(tr("Could not remove cookies"), "error");
        return;
    }
    emit toast(removed ? tr("Saved cookies removed") : tr("Could not remove cookies"), removed ? "success" : "error");
#else
    emit toast(tr("Cookie import is currently available on Android"), "info");
#endif
}

void AppController::refreshStorage() {
    const bool g = services_.hasStoragePermission();
    if (g == storageGranted_) return;
    storageGranted_ = g;
    emit storageChanged();
}

void AppController::onTaskUpdated(const nt::DownloadTask& t) {
    if (!model_.update(t)) return;  // removed by the user in the meantime
    if (t.state == nt::TaskState::Done) {
        const auto it = model_.find(t.id);
        emit toast(tr("Finished: %1").arg(it && !it->title.isEmpty() ? it->title : tr("download")), "success");
    } else if (t.state == nt::TaskState::Failed) {
        emit toast(tr("A download failed"), "error");
    }
}

void AppController::updateBackgroundState() {
    const int active = model_.activeCount();
    services_.setBackgroundActive(active > 0,
        active > 0 ? tr("Downloading %n file(s)", nullptr, active).toStdString() : std::string());
}
