// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "primaryitemmodel.h"

#include "database.h"
#include "databasemapping.h"
#include "menuitemmodel.h"

PrimaryItemModel::PrimaryItemModel(Database *database, MenuItemModel *menuItems, QObject *parent)
    : QSortFilterProxyModel(parent)
    , m_database(database)
{
    setSourceModel(menuItems);
    // Roles are looked up by number, never by the default (display) role
    setFilterRole(MenuItemModel::CategoryRole);

    connect(this, &QAbstractItemModel::rowsInserted, this, &PrimaryItemModel::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &PrimaryItemModel::countChanged);
    connect(this, &QAbstractItemModel::modelReset, this, &PrimaryItemModel::countChanged);
    connect(this, &QAbstractItemModel::layoutChanged, this, &PrimaryItemModel::countChanged);

    // The items of the other categories do not show in this list, but they change what is offered
    connect(menuItems, &QAbstractItemModel::rowsInserted, this, &PrimaryItemModel::offeredCountChanged);
    connect(menuItems, &QAbstractItemModel::rowsRemoved, this, &PrimaryItemModel::offeredCountChanged);
    connect(menuItems, &QAbstractItemModel::modelReset, this, &PrimaryItemModel::offeredCountChanged);
    connect(menuItems, &QAbstractItemModel::layoutChanged, this, &PrimaryItemModel::offeredCountChanged);
    connect(menuItems, &QAbstractItemModel::dataChanged, this, &PrimaryItemModel::offeredCountChanged);
}

bool PrimaryItemModel::offersCategory(int category)
{
    return category == ItemCategory::Beer || category == ItemCategory::Drink || category == ItemCategory::Wine;
}

void PrimaryItemModel::setCategory(int category)
{
    if (category == m_category)
        return;
    beginFilterChange();
    m_category = category;
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
    emit categoryChanged();
    emit countChanged();
}

int PrimaryItemModel::offeredCount() const
{
    int offered = 0;
    for (int row = 0; row < sourceModel()->rowCount(); ++row) {
        if (offersCategory(sourceModel()->data(sourceModel()->index(row, 0), MenuItemModel::CategoryRole).toInt()))
            ++offered;
    }
    return offered;
}

int PrimaryItemModel::offeredCategoryOf(qint64 itemId) const
{
    for (int row = 0; row < sourceModel()->rowCount(); ++row) {
        const QModelIndex item = sourceModel()->index(row, 0);
        if (sourceModel()->data(item, MenuItemModel::IdRole).toLongLong() != itemId)
            continue;
        const int category = sourceModel()->data(item, MenuItemModel::CategoryRole).toInt();
        return offersCategory(category) ? category : -1;
    }
    return -1;
}

qint64 PrimaryItemModel::defaultItemId() const
{
    // The item chosen last, also when its session was deleted for having no beer
    if (const std::optional<QString> stored = m_database->setting(DatabaseMapping::lastBeerKey())) {
        bool ok = false;
        const qint64 id = stored->toLongLong(&ok);
        if (ok && offeredCategoryOf(id) >= 0)
            return id;
    }
    std::optional<Check> check = m_database->currentCheck();
    std::optional<Guest> guest = check ? m_database->guest(check->guestId) : m_database->firstGuest();
    if (guest) {
        const std::optional<Item> last = m_database->lastBeer(guest->id);
        if (last && offeredCategoryOf(last->id) >= 0)
            return last->id;
    }

    // The first item of the first non-empty category (the source model is sorted by category, but the rank is compared anyway)
    qint64 first = -1;
    int firstRank = -1;
    for (int row = 0; row < sourceModel()->rowCount(); ++row) {
        const QModelIndex item = sourceModel()->index(row, 0);
        const int category = sourceModel()->data(item, MenuItemModel::CategoryRole).toInt();
        if (!offersCategory(category))
            continue;
        const int rank = Category::rankOf(static_cast<ItemCategory::Value>(category));
        if (first < 0 || rank < firstRank) {
            first = sourceModel()->data(item, MenuItemModel::IdRole).toLongLong();
            firstRank = rank;
        }
    }
    return first;
}

int PrimaryItemModel::defaultCategory() const
{
    const int category = offeredCategoryOf(defaultItemId());
    return category < 0 ? ItemCategory::Beer : category;
}

int PrimaryItemModel::indexOfId(qint64 itemId) const
{
    for (int row = 0; row < rowCount(); ++row) {
        if (data(index(row, 0), MenuItemModel::IdRole).toLongLong() == itemId)
            return row;
    }
    return -1;
}

bool PrimaryItemModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    const QModelIndex item = sourceModel()->index(sourceRow, 0, sourceParent);
    return sourceModel()->data(item, MenuItemModel::CategoryRole).toInt() == m_category;
}
