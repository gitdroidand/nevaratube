#include "app/download_model.h"

#include <algorithm>

namespace {
bool isFinished(int s) { return s >= static_cast<int>(nt::TaskState::Done); }
}

int DownloadModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(items_.size());
}

QVariant DownloadModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= static_cast<int>(items_.size())) return {};
    const Item& it = items_[static_cast<std::size_t>(index.row())];
    switch (role) {
        case IdRole: return it.id;
        case TitleRole: return it.title;
        case UrlRole: return it.url;
        case FormatRole: return it.format;
        case StateRole: return it.state;
        case ProgressRole: return it.progress;
        case SpeedRole: return it.speed;
        case EtaRole: return it.eta;
        case ErrorRole: return it.error;
        default: return {};
    }
}

QHash<int, QByteArray> DownloadModel::roleNames() const {
    return {{IdRole, "itemId"},     {TitleRole, "title"}, {UrlRole, "url"},
            {FormatRole, "format"}, {StateRole, "taskState"}, {ProgressRole, "progress"},
            {SpeedRole, "speed"},   {EtaRole, "eta"},     {ErrorRole, "error"}};
}

int DownloadModel::indexOf(quint64 id) const {
    for (std::size_t i = 0; i < items_.size(); ++i)
        if (items_[i].id == id) return static_cast<int>(i);
    return -1;
}

void DownloadModel::add(const nt::DownloadTask& t, const QString& titleHint) {
    Item it;
    it.id = t.id;
    it.url = QString::fromStdString(t.url);
    it.format = QString::fromStdString(t.format);
    it.title = titleHint;
    it.state = static_cast<int>(t.state);
    beginInsertRows({}, 0, 0);
    items_.insert(items_.begin(), std::move(it));
    endInsertRows();
    emit countsChanged();
}

bool DownloadModel::update(const nt::DownloadTask& t) {
    const int row = indexOf(t.id);
    if (row < 0) return false;
    Item& it = items_[static_cast<std::size_t>(row)];
    const int oldState = it.state;
    if (!t.title.empty()) it.title = QString::fromStdString(t.title);
    it.state = static_cast<int>(t.state);
    it.progress = t.progress;
    it.speed = QString::fromStdString(t.speed);
    it.eta = QString::fromStdString(t.eta);
    it.error = QString::fromStdString(t.error);
    emit dataChanged(index(row), index(row));
    if (oldState != it.state) emit countsChanged();
    return true;
}

void DownloadModel::remove(quint64 id) {
    const int row = indexOf(id);
    if (row < 0) return;
    beginRemoveRows({}, row, row);
    items_.erase(items_.begin() + row);
    endRemoveRows();
    emit countsChanged();
}

int DownloadModel::clearFinished() {
    int removed = 0;
    for (int row = static_cast<int>(items_.size()) - 1; row >= 0; --row) {
        if (!isFinished(items_[static_cast<std::size_t>(row)].state)) continue;
        beginRemoveRows({}, row, row);
        items_.erase(items_.begin() + row);
        endRemoveRows();
        ++removed;
    }
    if (removed) emit countsChanged();
    return removed;
}

std::optional<DownloadModel::Item> DownloadModel::find(quint64 id) const {
    const int row = indexOf(id);
    if (row < 0) return std::nullopt;
    return items_[static_cast<std::size_t>(row)];
}

int DownloadModel::activeCount() const {
    return static_cast<int>(std::count_if(items_.begin(), items_.end(),
        [](const Item& i) { return i.state == 0 || i.state == 1; }));
}
int DownloadModel::doneCount() const {
    return static_cast<int>(std::count_if(items_.begin(), items_.end(),
        [](const Item& i) { return i.state == static_cast<int>(nt::TaskState::Done); }));
}
int DownloadModel::finishedCount() const {
    return static_cast<int>(std::count_if(items_.begin(), items_.end(),
        [](const Item& i) { return isFinished(i.state); }));
}
