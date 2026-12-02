// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "menucategorymodel.h"

MenuCategoryModel::MenuCategoryModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    // Roles are looked up by number, never by the default (display) role
    setFilterRole(MenuItemModel::CategoryRole);
    connect(this, &QAbstractItemModel::rowsInserted, this, &MenuCategoryModel::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &MenuCategoryModel::countChanged);
    connect(this, &QAbstractItemModel::modelReset, this, &MenuCategoryModel::countChanged);
    connect(this, &QAbstractItemModel::layoutChanged, this, &MenuCategoryModel::countChanged);
}

MenuItemModel *MenuCategoryModel::menuItemModel() const
{
    return qobject_cast<MenuItemModel *>(sourceModel());
}

void MenuCategoryModel::setMenuItemModel(MenuItemModel *model)
{
    if (model == sourceModel())
        return;
    setSourceModel(model);
    emit menuItemModelChanged();
    emit countChanged();
}

int MenuCategoryModel::category() const
{
    return m_category;
}

void MenuCategoryModel::setCategory(int category)
{
    if (category == m_category)
        return;
    beginFilterChange();
    m_category = category;
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
    emit categoryChanged();
    emit countChanged();
}

QList<int> MenuCategoryModel::excludedItemIds() const
{
    return m_excludedItemIds;
}

void MenuCategoryModel::setExcludedItemIds(const QList<int> &ids)
{
    if (ids == m_excludedItemIds)
        return;
    beginFilterChange();
    m_excludedItemIds = ids;
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
    emit excludedItemIdsChanged();
    emit countChanged();
}

bool MenuCategoryModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    const QModelIndex item = sourceModel()->index(sourceRow, 0, sourceParent);
    return sourceModel()->data(item, MenuItemModel::CategoryRole).toInt() == m_category
        && !m_excludedItemIds.contains(sourceModel()->data(item, MenuItemModel::IdRole).toInt());
}
