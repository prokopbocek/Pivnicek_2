// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "locationmodel.h"

#include "repositories.h"

#include <algorithm>

LocationModel::LocationModel(QObject *parent)
    : SelectableListModel(parent)
{
    m_collator.setCaseSensitivity(Qt::CaseInsensitive);
    reload();

    RepositoryNotifier *notifier = Repositories::instance().locations().notifier();
    connect(notifier, &RepositoryNotifier::added, this, &LocationModel::locationAdded);
    connect(notifier, &RepositoryNotifier::changed, this, &LocationModel::locationChanged);
    connect(notifier, &RepositoryNotifier::removed, this, &LocationModel::locationRemoved);
    connect(notifier, &RepositoryNotifier::reset, this, &LocationModel::reload);
}

int LocationModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_locations.size());
}

QVariant LocationModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_locations.size())
        return {};
    const Location &location = m_locations.at(index.row());
    switch (role) {
    case IdRole:
        return location.id;
    case NameRole:
        return location.name;
    case SelectedRole:
        return isSelected(index.row());
    default:
        return {};
    }
}

QHash<int, QByteArray> LocationModel::roleNames() const
{
    return {
        {IdRole, "locationId"}, // not "id": that is a reserved word in QML delegates
        {NameRole, "name"},
        {SelectedRole, "selected"},
    };
}

int LocationModel::validate(const QString &name, qint64 ignoredId) const
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return NameMissing;
    for (const Location &location : m_locations) {
        if (location.id != ignoredId && location.name.compare(trimmed, Qt::CaseInsensitive) == 0)
            return NameTaken;
    }
    return 0;
}

qint64 LocationModel::add(const QString &name)
{
    if (validate(name) != 0)
        return -1;
    Location location;
    location.name = name.trimmed();
    // The model shows the new location when the repository notifies
    return Repositories::instance().locations().add(location);
}

bool LocationModel::rename(qint64 id, const QString &name)
{
    const int row = indexOfId(id);
    if (row < 0 || validate(name, id) != 0)
        return false;

    Location location = m_locations.at(row);
    location.name = name.trimmed();
    return Repositories::instance().locations().update(location);
}

void LocationModel::reload()
{
    QList<Location> locations;
    QSet<qint64> ids;
    for (const std::shared_ptr<const Location> &location : Repositories::instance().locations()) {
        locations.append(*location);
        ids.insert(location->id);
    }
    std::sort(locations.begin(), locations.end(),
              [this](const Location &a, const Location &b) { return lessThan(a, b); });

    const int selected = selectedCount();
    beginResetModel();
    m_locations = locations;
    keepSelected(ids);
    endResetModel();
    emit countChanged();
    if (selectedCount() != selected)
        emit selectionChanged();
}

void LocationModel::locationAdded(qint64 id)
{
    const std::shared_ptr<const Location> stored = Repositories::instance().locations().get(id);
    if (!stored || indexOfId(id) >= 0)
        return;
    const int row = sortedRow(*stored);
    beginInsertRows({}, row, row);
    m_locations.insert(row, *stored);
    endInsertRows();
    emit countChanged();
}

void LocationModel::locationChanged(qint64 id)
{
    const std::shared_ptr<const Location> stored = Repositories::instance().locations().get(id);
    const int row = indexOfId(id);
    if (!stored || row < 0)
        return;

    // The new name can move the location to another place of the list
    const int newRow = sortedRow(*stored, row);
    m_locations[row] = *stored;
    if (newRow != row) {
        if (!beginMoveRows({}, row, row, {}, newRow > row ? newRow + 1 : newRow)) {
            // Cannot happen for a valid move; the list is only re-sorted without the animation
            beginResetModel();
            m_locations.move(row, newRow);
            endResetModel();
            return;
        }
        m_locations.move(row, newRow);
        endMoveRows();
    }
    emit dataChanged(index(newRow), index(newRow), {NameRole});
}

void LocationModel::locationRemoved(qint64 id)
{
    const int row = indexOfId(id);
    if (row < 0)
        return;
    const bool wasSelected = forgetSelected(id);
    beginRemoveRows({}, row, row);
    m_locations.removeAt(row);
    endRemoveRows();
    emit countChanged();
    if (wasSelected)
        emit selectionChanged();
}

bool LocationModel::remove(qint64 id)
{
    const int row = indexOfId(id);
    return row >= 0 && removeRows({row});
}

bool LocationModel::removeSelected()
{
    const QList<int> rows = selectedRows();
    return !rows.isEmpty() && removeRows(rows);
}

bool LocationModel::removeAll()
{
    const QList<int> rows = allRows();
    return !rows.isEmpty() && removeRows(rows);
}

bool LocationModel::removeRows(const QList<int> &rows)
{
    Repositories &repositories = Repositories::instance();
    QList<qint64> ids;
    for (const int row : rows)
        ids.append(m_locations.at(row).id);

    // One change: when a write fails nothing is deleted (the repository is read again). The model follows the
    // notifications of the repository.
    Repositories::Transaction transaction = repositories.transaction();
    if (!transaction.isActive())
        return false;
    for (const qint64 id : ids) {
        if (!repositories.locations().remove(id))
            return false;
    }
    return transaction.commit();
}

QVariantMap LocationModel::get(int row) const
{
    QVariantMap map;
    if (row < 0 || row >= m_locations.size())
        return map;
    const QHash<int, QByteArray> names = roleNames();
    for (auto it = names.cbegin(); it != names.cend(); ++it)
        map.insert(QString::fromLatin1(it.value()), data(index(row), it.key()));
    return map;
}

int LocationModel::indexOfId(qint64 id) const
{
    for (int row = 0; row < m_locations.size(); ++row) {
        if (m_locations.at(row).id == id)
            return row;
    }
    return -1;
}

qint64 LocationModel::defaultLocationId() const
{
    if (m_locations.isEmpty())
        return -1;
    const qint64 last = Repositories::instance().options().current().lastLocationId;
    return indexOfId(last) >= 0 ? last : m_locations.first().id;
}

qint64 LocationModel::idAt(int row) const
{
    return row >= 0 && row < m_locations.size() ? m_locations.at(row).id : -1;
}

bool LocationModel::lessThan(const Location &a, const Location &b) const
{
    const int byName = m_collator.compare(a.name, b.name);
    if (byName != 0)
        return byName < 0;
    return a.id < b.id;
}

int LocationModel::sortedRow(const Location &location, int ignoredRow) const
{
    int row = 0;
    for (int i = 0; i < m_locations.size(); ++i) {
        if (i != ignoredRow && lessThan(m_locations.at(i), location))
            ++row;
    }
    return row;
}
