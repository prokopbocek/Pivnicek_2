// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "locationmodel.h"

#include "database.h"
#include "databasemapping.h"

#include <algorithm>

LocationModel::LocationModel(Database *database, QObject *parent)
    : SelectableListModel(parent)
    , m_database(database)
{
    m_collator.setCaseSensitivity(Qt::CaseInsensitive);

    m_locations = m_database->locations();
    std::sort(m_locations.begin(), m_locations.end(),
              [this](const Location &a, const Location &b) { return lessThan(a, b); });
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
    location.id = m_database->insertLocation(location.name);
    if (location.id < 0) {
        qWarning("Cannot save the location: %s", qPrintable(m_database->lastError()));
        return -1;
    }

    const int row = sortedRow(location);
    beginInsertRows({}, row, row);
    m_locations.insert(row, location);
    endInsertRows();
    emit countChanged();
    return location.id;
}

bool LocationModel::rename(qint64 id, const QString &name)
{
    const int row = indexOfId(id);
    if (row < 0 || validate(name, id) != 0)
        return false;

    Location location = m_locations.at(row);
    location.name = name.trimmed();
    if (!m_database->updateLocation(location)) {
        qWarning("Cannot save the location: %s", qPrintable(m_database->lastError()));
        return false;
    }

    // The new name can move the location to another place of the list
    const int newRow = sortedRow(location, row);
    m_locations[row] = location;
    if (newRow != row) {
        if (!beginMoveRows({}, row, row, {}, newRow > row ? newRow + 1 : newRow)) {
            // Cannot happen for a valid move; the list is only re-sorted without the animation
            beginResetModel();
            m_locations.move(row, newRow);
            endResetModel();
            return true;
        }
        m_locations.move(row, newRow);
        endMoveRows();
    }
    emit dataChanged(index(newRow), index(newRow), {NameRole});
    return true;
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
    // One change: when a write fails nothing is deleted
    if (!m_database->beginTransaction())
        return false;
    for (const int row : rows) {
        if (!m_database->removeLocation(m_locations.at(row).id)) {
            qWarning("Cannot delete the locations: %s", qPrintable(m_database->lastError()));
            m_database->rollbackTransaction();
            return false;
        }
    }
    if (!m_database->commitTransaction()) {
        m_database->rollbackTransaction();
        return false;
    }

    bool wasSelected = false;
    for (auto it = rows.crbegin(); it != rows.crend(); ++it) {
        wasSelected |= forgetSelected(m_locations.at(*it).id);
        beginRemoveRows({}, *it, *it);
        m_locations.removeAt(*it);
        endRemoveRows();
    }
    emit countChanged();
    if (wasSelected)
        emit selectionChanged();
    return true;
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
    const std::optional<QString> stored = m_database->setting(DatabaseMapping::lastLocationKey());
    bool ok = false;
    const qint64 last = stored ? stored->toLongLong(&ok) : -1;
    return ok && indexOfId(last) >= 0 ? last : m_locations.first().id;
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
