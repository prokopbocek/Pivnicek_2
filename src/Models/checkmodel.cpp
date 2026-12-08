// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "checkmodel.h"

#include "database.h"
#include "repositories.h"
#include "variantconversion.h"

#include <QDateTime>

CheckModel::CheckModel(Database *database, QObject *parent)
    : QAbstractListModel(parent)
    , m_database(database)
{
    // The entries of the check of the current session
    if (const std::optional<Check> check = m_database->currentCheck())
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
    const Entry &entry = m_entries.at(index.row());
    switch (role) {
    case IdRole:
        return entry.id;
    case MenuItemIdRole:
        return entry.itemId;
    case CategoryRole:
        return static_cast<int>(entry.item.category);
    case NameRole:
        return entry.item.name;
    case PriceRole:
        return VariantConversion::toVariant(entry.item.price);
    case VolumeMlRole:
        return VariantConversion::toVariant(entry.item.volumeMl);
    case AlcoholRole:
        return VariantConversion::toVariant(entry.item.alcohol);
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
    const std::shared_ptr<const Item> item = Repositories::instance().items().get(menuItemId);
    if (!item)
        return false;

    // The entry and its first addition record are written together
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    Entry entry = Entry::fromItem(*item);
    entry.checkId = m_checkId;
    if (!m_database->beginTransaction())
        return false;
    entry.id = m_database->insertCheckEntry(m_checkId, entry);
    if (entry.id < 0 || m_database->insertEntryRecord(entry.id, now) < 0) {
        m_database->rollbackTransaction();
        return false;
    }
    if (!m_database->commitTransaction())
        return false;
    entry.additionTimes.append(now);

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
        if (m_entries.at(row).itemId == menuItemId) {
            m_entries[row].itemId = -1;
            emit dataChanged(index(row), index(row), {MenuItemIdRole});
        }
    }
}

bool CheckModel::setCounter(int row, int count)
{
    // Every "+" is recorded and every "-" takes the last record back (SPEC.MD 3.14); the counter and the record are written together
    const qint64 id = m_entries.at(row).id;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (!m_database->beginTransaction())
        return false;
    const bool added = count > m_entries.at(row).count;
    const bool ok = m_database->setCheckEntryCount(id, count)
        && (added ? m_database->insertEntryRecord(id, now) >= 0 : m_database->removeLastEntryRecord(id));
    if (!ok) {
        m_database->rollbackTransaction();
        return false;
    }
    if (!m_database->commitTransaction())
        return false;
    m_entries[row].count = count;
    if (added)
        m_entries[row].additionTimes.append(now);
    else if (!m_entries.at(row).additionTimes.isEmpty())
        m_entries[row].additionTimes.removeLast();
    emit dataChanged(index(row), index(row), {CountRole});
    return true;
}
