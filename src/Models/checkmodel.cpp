// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "checkmodel.h"

#include "beercheckrulesservice.h"
#include "repositories.h"
#include "variantconversion.h"

#include <QDateTime>

CheckModel::CheckModel(QObject *parent)
    : QAbstractListModel(parent)
{
    // The entries of the check of the current session
    if (const std::shared_ptr<const Check> check = Repositories::instance().currentCheck())
        m_checkId = check->id;
    reload();

    // The model follows the repository: an entry of its check that is added, changed or removed (by the model, the session
    // controller or the deletion of an item) shows at once
    RepositoryNotifier *notifier = Repositories::instance().entries().notifier();
    connect(notifier, &RepositoryNotifier::added, this, &CheckModel::entryAdded);
    connect(notifier, &RepositoryNotifier::changed, this, &CheckModel::entryChanged);
    connect(notifier, &RepositoryNotifier::removed, this, &CheckModel::entryRemoved);
    connect(notifier, &RepositoryNotifier::reset, this, &CheckModel::reload);

    // The primary entry is a property of the check
    RepositoryNotifier *checkNotifier = Repositories::instance().checks().notifier();
    connect(checkNotifier, &RepositoryNotifier::changed, this, [this](qint64 checkId) {
        if (checkId == m_checkId)
            refreshPrimary();
    });
    connect(checkNotifier, &RepositoryNotifier::removed, this, [this](qint64 checkId) {
        if (checkId == m_checkId)
            refreshPrimary();
    });
    connect(checkNotifier, &RepositoryNotifier::reset, this, &CheckModel::refreshPrimary);
}

int CheckModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_entries.size());
}

QVariant CheckModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_entries.size())
        return {};
    const Entry &entry = *m_entries.at(index.row());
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
    case PrimaryRole:
        return entry.id == m_primaryEntryId;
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
        {PrimaryRole, "primary"},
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

    // The entry and its first addition record are written together; the row is inserted by the notification of the repository
    Entry entry = Entry::fromItem(*item);
    entry.checkId = m_checkId;
    entry.additionTimes.append(QDateTime::currentMSecsSinceEpoch());
    return BeerCheckRulesService::addEntry(Repositories::instance(), entry) >= 0;
}

bool CheckModel::increment(int row)
{
    if (row < 0 || row >= m_entries.size())
        return false;
    return setCounter(row, m_entries.at(row)->count + 1);
}

bool CheckModel::decrement(int row)
{
    if (row < 0 || row >= m_entries.size())
        return false;
    // "-" on an entry with counter 0 removes the entry
    if (m_entries.at(row)->count <= 0)
        return remove(row);
    return setCounter(row, m_entries.at(row)->count - 1);
}

bool CheckModel::remove(int row)
{
    return row >= 0 && row < m_entries.size() && BeerCheckRulesService::removeEntry(Repositories::instance(), m_entries.at(row)->id);
}

void CheckModel::reload()
{
    beginResetModel();
    m_entries = Repositories::instance().entries().ofCheck(m_checkId);
    const std::shared_ptr<const Check> check = Repositories::instance().checks().get(m_checkId);
    m_primaryEntryId = check ? check->primaryEntryId : -1;
    endResetModel();
    emit countChanged();
}

int CheckModel::rowOfEntry(qint64 entryId) const
{
    for (int row = 0; row < m_entries.size(); ++row) {
        if (m_entries.at(row)->id == entryId)
            return row;
    }
    return -1;
}

void CheckModel::refreshPrimary()
{
    const std::shared_ptr<const Check> check = Repositories::instance().checks().get(m_checkId);
    const qint64 primaryEntryId = check ? check->primaryEntryId : -1;
    if (primaryEntryId == m_primaryEntryId)
        return;
    const qint64 previous = m_primaryEntryId;
    m_primaryEntryId = primaryEntryId;
    for (const qint64 entryId : {previous, primaryEntryId}) {
        const int row = rowOfEntry(entryId);
        if (row >= 0)
            emit dataChanged(index(row), index(row), {PrimaryRole});
    }
}

void CheckModel::entryAdded(qint64 entryId)
{
    const std::shared_ptr<const Entry> entry = Repositories::instance().entries().get(entryId);
    if (!entry || entry->checkId != m_checkId || rowOfEntry(entryId) >= 0)
        return;
    // A new entry is the last one of its check
    const int row = static_cast<int>(m_entries.size());
    beginInsertRows({}, row, row);
    m_entries.append(entry);
    endInsertRows();
    emit countChanged();
}

void CheckModel::entryChanged(qint64 entryId)
{
    const int row = rowOfEntry(entryId);
    if (row < 0)
        return;
    const std::shared_ptr<const Entry> entry = Repositories::instance().entries().get(entryId);
    if (!entry)
        return;
    // Only the roles that differ are announced (a change of the addition times alone shows nowhere)
    const Entry &before = *m_entries.at(row);
    QList<int> roles;
    if (before.itemId != entry->itemId)
        roles.append(MenuItemIdRole);
    if (before.item.category != entry->item.category)
        roles.append(CategoryRole);
    if (before.item.name != entry->item.name)
        roles.append(NameRole);
    if (before.item.price != entry->item.price)
        roles.append(PriceRole);
    if (before.item.volumeMl != entry->item.volumeMl)
        roles.append(VolumeMlRole);
    if (before.item.alcohol != entry->item.alcohol)
        roles.append(AlcoholRole);
    if (before.count != entry->count)
        roles.append(CountRole);
    m_entries[row] = entry;
    if (!roles.isEmpty())
        emit dataChanged(index(row), index(row), roles);
}

void CheckModel::entryRemoved(qint64 entryId)
{
    const int row = rowOfEntry(entryId);
    if (row < 0)
        return;
    beginRemoveRows({}, row, row);
    m_entries.removeAt(row);
    endRemoveRows();
    emit countChanged();
}

bool CheckModel::setCounter(int row, int count)
{
    // Every "+" is recorded and every "-" takes the last record back (SPEC.MD 3.14); the counter and the record are written together
    Entry entry = *m_entries.at(row);
    if (count > entry.count)
        entry.additionTimes.append(QDateTime::currentMSecsSinceEpoch());
    else if (!entry.additionTimes.isEmpty())
        entry.additionTimes.removeLast();
    entry.count = count;
    return BeerCheckRulesService::updateEntry(Repositories::instance(), entry);
}
