#pragma once
#include <QObject>
#include <QSettings>
#include <QString>
#include <QUrl>
#include <atomic>

#include "app/download_model.h"
#include "core/download_queue.h"
#include "core/extractor.h"
#include "platform/api/platform.h"

// Bridge between the Qt Quick UI and the Qt-free core. Exposed to QML as "app".
class AppController final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject* downloads READ downloads CONSTANT)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(bool isMobile READ isMobile CONSTANT)
    Q_PROPERTY(bool canChooseFolder READ canChooseFolder CONSTANT)

    Q_PROPERTY(int themeMode READ themeMode WRITE setThemeMode NOTIFY themeModeChanged)
    Q_PROPERTY(QString downloadDir READ downloadDir NOTIFY downloadDirChanged)
    Q_PROPERTY(int maxParallel READ maxParallel WRITE setMaxParallel NOTIFY maxParallelChanged)
    Q_PROPERTY(bool disclaimerAccepted READ disclaimerAccepted NOTIFY disclaimerAcceptedChanged)

    Q_PROPERTY(int infoState READ infoState NOTIFY infoChanged)  // 0 idle 1 loading 2 ready 3 error
    Q_PROPERTY(QString infoTitle READ infoTitle NOTIFY infoChanged)
    Q_PROPERTY(QString infoDuration READ infoDuration NOTIFY infoChanged)
    Q_PROPERTY(QString infoThumb READ infoThumb NOTIFY infoChanged)
    Q_PROPERTY(QString infoError READ infoError NOTIFY infoChanged)

    Q_PROPERTY(bool toolsChecked READ toolsChecked NOTIFY toolsChanged)
    Q_PROPERTY(QString ytdlpVersion READ ytdlpVersion NOTIFY toolsChanged)
    Q_PROPERTY(bool ffmpegOk READ ffmpegOk NOTIFY toolsChanged)

    Q_PROPERTY(bool needsStoragePermission READ needsStoragePermission CONSTANT)
    Q_PROPERTY(bool storageGranted READ storageGranted NOTIFY storageChanged)

    Q_PROPERTY(int activeCount READ activeCount NOTIFY countsChanged)
    Q_PROPERTY(int doneCount READ doneCount NOTIFY countsChanged)
    Q_PROPERTY(int finishedCount READ finishedCount NOTIFY countsChanged)

public:
    AppController(nt::IExtractor& extractor, nt::IProcess& process, nt::IPaths& paths,
                  nt::IPlatformServices& services, QObject* parent = nullptr);

    QObject* downloads() { return &model_; }
    DownloadModel& model() { return model_; }
    QString version() const;
    bool isMobile() const { return services_.isMobile(); }
    bool canChooseFolder() const { return !services_.isMobile(); }

    int themeMode() const { return themeMode_; }
    void setThemeMode(int m);
    QString downloadDir() const { return downloadDir_; }
    int maxParallel() const { return maxParallel_; }
    void setMaxParallel(int n);
    bool disclaimerAccepted() const { return disclaimerAccepted_; }

    int infoState() const { return infoState_; }
    QString infoTitle() const { return infoTitle_; }
    QString infoDuration() const { return infoDuration_; }
    QString infoThumb() const { return infoThumb_; }
    QString infoError() const { return infoError_; }

    bool toolsChecked() const { return toolsChecked_; }
    QString ytdlpVersion() const { return ytdlpVersion_; }
    bool ffmpegOk() const { return ffmpegOk_; }

    bool needsStoragePermission() const { return services_.needsStoragePermission(); }
    bool storageGranted() const { return storageGranted_; }

    int activeCount() const { return model_.activeCount(); }
    int doneCount() const { return model_.doneCount(); }
    int finishedCount() const { return model_.finishedCount(); }

    Q_INVOKABLE QString normalizeUrl(const QString& text) const;  // "" when not a usable URL
    Q_INVOKABLE void fetchInfo(const QString& url);
    Q_INVOKABLE void clearInfo();
    Q_INVOKABLE bool download(const QString& url, const QString& formatKey);
    Q_INVOKABLE void cancel(quint64 id);
    Q_INVOKABLE void retry(quint64 id);
    Q_INVOKABLE void remove(quint64 id);
    Q_INVOKABLE void clearFinished();
    Q_INVOKABLE void acceptDisclaimer();
    Q_INVOKABLE void setDownloadDirFromUrl(const QUrl& folder);
    Q_INVOKABLE void openDownloadFolder();
    Q_INVOKABLE void checkTools();
    Q_INVOKABLE void requestStoragePermission();
    Q_INVOKABLE void refreshStorage();
    Q_INVOKABLE void importCookies();
    Q_INVOKABLE void removeCookies();

signals:
    void themeModeChanged();
    void downloadDirChanged();
    void maxParallelChanged();
    void disclaimerAcceptedChanged();
    void infoChanged();
    void toolsChanged();
    void storageChanged();
    void countsChanged();
    // kind: "info" | "success" | "error"
    void toast(const QString& message, const QString& kind);

private:
    void onTaskUpdated(const nt::DownloadTask& t);
    void updateBackgroundState();
    bool ensureDownloadDir();

    nt::IExtractor& extractor_;
    nt::IProcess& process_;
    nt::IPaths& paths_;
    nt::IPlatformServices& services_;

    QSettings settings_;
    DownloadModel model_;
    nt::DownloadQueue queue_;

    int themeMode_ = 0;
    QString downloadDir_;
    int maxParallel_ = 2;
    bool disclaimerAccepted_ = false;

    int infoState_ = 0;
    QString infoTitle_, infoDuration_, infoThumb_, infoError_, infoUrl_;
    std::atomic<int> infoGeneration_{0};

    bool toolsChecked_ = false;
    QString ytdlpVersion_;
    bool ffmpegOk_ = false;
    bool storageGranted_ = true;
};
