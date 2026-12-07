// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "checkmodel.h"

#include "database.h"

#include <QDateTime>

CheckModel::CheckModel(Database *database, QObject *parent)
    : QAbstractListModel(parent)
    , m_database(database)
{
    // The entries of the check of the current session
    if (const std::optional<GuestCheck> check = m_database->currentCheck())
        m_checkId = check->id;
    reload();
}

int CheckModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_entries.size());
}

QVariant CheckModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_entries.size())
        return {};
    const CheckEntryData &entry = m_entries.at(index.row());
    switch (role) {
    case IdRole:
        return entry.id;
    case MenuItemIdRole:
        return entry.item.id;
    case CategoryRole:
        return static_cast<int>(entry.item.category);
    case NameRole:
        return entry.item.name;
    case PriceRole:
        return ItemData::toVariant(entry.item.price);
    case VolumeMlRole:
        return ItemData::toVariant(entry.item.volumeMl);
    case AlcoholRole:
        return ItemData::toVariant(entry.item.alcohol);
    case CountRole:
        return entry.count;
    default:
        return {};
    }
}

QHash<int, QByteArray> CheckModel::roleNames() const
{
    return {
        {IdRole, "entryId"}, // not "id": that is a reserved word in QML delegates
        {MenuItemIdRole, "menuItemId"},
        {CategoryRole, "category"},
        {NameRole, "name"},
        {PriceRole, "price"},
        {VolumeMlRole, "volumeMl"},
        {AlcoholRole, "alcohol"},
        {CountRole, "count"},
    };
}

void CheckModel::setCheckId(qint64 checkId)
{
    if (checkId == m_checkId)
        return;
    m_checkId = checkId;
    reload();
}

bool CheckModel::addMenuItem(qint64 menuItemId)
{
    if (m_checkId < 0)
        return false;
    const std::optional<MenuItemData> item = m_database->menuItem(menuItemId);
    if (!item)
        return false;

    // The entry and its first addition record are written together
    CheckEntryData entry;
    entry.item = *item;
    entry.count = 1;
    if (!m_database->beginTransaction())
        return false;
    entry.id = m_database->insertCheckEntry(m_checkId, entry);
    if (entry.id < 0 || m_database->insertEntryRecord(entry.id, QDateTime::currentMSecsSinceEpoch()) < 0) {
        m_database->rollbackTransaction();
        return false;
    }
    if (!m_database->commitTransaction())
        return false;

    const int row = static_cast<int>(m_entries.size());
    beginInsertRows({}, row, row);
    m_entries.append(entry);
    endInsertRows();
    emit countChanged();
    return true;
}

bool CheckModel::increment(int row)
{
    if (row < 0 || row >= m_entries.size())
        return false;
    return setCounter(row, m_entries.at(row).count + 1);
}

bool CheckModel::decrement(int row)
{
    if (row < 0 || row >= m_entries.size())
        return false;
    // "-" on an entry with counter 0 removes the entry
    if (m_entries.at(row).count <= 0)
        return remove(row);
    return setCounter(row, m_entries.at(row).count - 1);
}

bool CheckModel::remove(int row)
{
    if (row < 0 || row >= m_entries.size() || !m_database->removeCheckEntry(m_entries.at(row).id))
        return false;

    beginRemoveRows({}, row, row);
    m_entries.removeAt(row);
    endRemoveRows();
    emit countChanged();
    return true;
}

void CheckModel::reload()
{
    beginResetModel();
    m_entries = m_database->checkEntries(m_checkId);
    endResetModel();
    emit countChanged();
}

void CheckModel::forgetMenuItem(qint64 menuItemId)
{
    for (int row = 0; row < m_entries.size(); ++row) {
        if (m_entries.at(row).item.id == menuItemId) {
            m_entries[row].item.id = -1;
            emit dataChanged(index(row), index(row), {MenuItemIdRole});
        }
    }
}

bool CheckModel::setCounter(int row, int count)
{
    // Every "+" is recorded and every "-" takes the last record back (SPEC.MD 3.14); the counter and the record are written together
    const qint64 id = m_entries.at(row).id;
    if (!m_database->beginTransaction())
        return false;
    const bool added = count > m_entries.at(row).count;
    const bool ok = m_database->setCheckEntryCount(id, count)
        && (added ? m_database->insertEntryRecord(id, QDateTime::currentMSecsSinceEpoch()) >= 0
                  : m_database->removeLastEntryRecord(id));
    if (!ok) {
        m_database->rollbackTransaction();
        return false;
    }
    if (!m_database->commitTransaction())
        return false;
    m_entries[row].count = count;
    emit dataChanged(index(row), index(row), {CountRole});
    return true;
}
