#pragma once
#include <QAbstractListModel>
#include <QString>
#include <optional>
#include <vector>

#include "core/download_task.h"

class DownloadModel final : public QAbstractListModel {
    Q_OBJECT
public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        TitleRole,
        UrlRole,
        FormatRole,
        StateRole,
        ProgressRole,
        SpeedRole,
        EtaRole,
        ErrorRole,
    };

    struct Item {
        quint64 id = 0;
        QString title, url, format, speed, eta, error;
        int state = 0;
        double progress = 0.0;
    };

    explicit DownloadModel(QObject* parent = nullptr) : QAbstractListModel(parent) {}

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void add(const nt::DownloadTask& task, const QString& titleHint);  // newest first
    bool update(const nt::DownloadTask& task);                         // false if unknown
    void remove(quint64 id);
    int clearFinished();
    std::optional<Item> find(quint64 id) const;

    int activeCount() const;  // queued + running
    int doneCount() const;
    int finishedCount() const;  // done + failed + cancelled

signals:
    void countsChanged();

private:
    int indexOf(quint64 id) const;
    std::vector<Item> items_;
};
