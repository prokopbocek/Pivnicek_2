// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "beermodel.h"

#include "database.h"
#include "menuitemmodel.h"

BeerModel::BeerModel(Database *database, MenuItemModel *menuItems, QObject *parent)
    : QSortFilterProxyModel(parent)
    , m_database(database)
{
    setSourceModel(menuItems);
    // Roles are looked up by number, never by the default (display) role
    setFilterRole(MenuItemModel::CategoryRole);

    connect(this, &QAbstractItemModel::rowsInserted, this, &BeerModel::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &BeerModel::countChanged);
    connect(this, &QAbstractItemModel::modelReset, this, &BeerModel::countChanged);
    connect(this, &QAbstractItemModel::layoutChanged, this, &BeerModel::countChanged);
}

qint64 BeerModel::defaultItemId() const
{
    // The beer chosen last, also when its session was deleted for having no beer
    if (const std::optional<QString> stored = m_database->setting(lastBeerKey())) {
        bool ok = false;
        const qint64 id = stored->toLongLong(&ok);
        if (ok && indexOfId(id) >= 0)
            return id;
    }
    std::optional<GuestCheck> check = m_database->currentCheck();
    std::optional<Guest> guest = check ? m_database->guest(check->guestId) : m_database->firstGuest();
    if (guest) {
        const std::optional<MenuItemData> last = m_database->lastBeer(guest->id);
        if (last && indexOfId(last->id) >= 0)
            return last->id;
    }
    return rowCount() > 0 ? data(index(0, 0), MenuItemModel::IdRole).toLongLong() : -1;
}

int BeerModel::indexOfId(qint64 itemId) const
{
    for (int row = 0; row < rowCount(); ++row) {
        if (data(index(row, 0), MenuItemModel::IdRole).toLongLong() == itemId)
            return row;
    }
    return -1;
}

bool BeerModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    const QModelIndex item = sourceModel()->index(sourceRow, 0, sourceParent);
    return sourceModel()->data(item, MenuItemModel::CategoryRole).toInt() == ItemCategory::Beer;
}
