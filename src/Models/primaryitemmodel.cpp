// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "primaryitemmodel.h"

#include "database.h"
#include "menuitemmodel.h"
#include "repositories.h"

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
    Repositories &repositories = Repositories::instance();
    const qint64 chosen = repositories.options().current().lastBeerItemId;
    if (chosen >= 0 && offeredCategoryOf(chosen) >= 0)
        return chosen;
    const std::optional<Check> check = m_database->currentCheck();
    const std::shared_ptr<const Guest> guest = check ? repositories.guests().get(check->guestId)
                                                     : repositories.guests().first();
    if (guest) {
        const std::optional<qint64> last = m_database->lastBeerItemId(guest->id);
        if (last && offeredCategoryOf(*last) >= 0)
            return *last;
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
