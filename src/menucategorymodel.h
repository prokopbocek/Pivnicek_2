// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "item.h"
#include "menuitemmodel.h"

#include <QSortFilterProxyModel>
#include <QtQmlIntegration/qqmlintegration.h>

// The items of one category of the menu (SPEC.MD 3.19): a filter of MenuItemModel for the lists with the category
// toolbar (the menu configuration screen, the item picker of the standard check). The order of the source model
// (SPEC.MD 3.11 point 4) is kept. Created in QML next to the list it feeds.
class MenuCategoryModel : public QSortFilterProxyModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(MenuItemModel *menuItemModel READ menuItemModel WRITE setMenuItemModel NOTIFY menuItemModelChanged FINAL)
    Q_PROPERTY(int category READ category WRITE setCategory NOTIFY categoryChanged FINAL)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged FINAL)
    // The ids of the items that are not offered (the items already on a beer check that is being edited, SPEC.MD 3.14)
    Q_PROPERTY(QList<int> excludedItemIds READ excludedItemIds WRITE setExcludedItemIds NOTIFY excludedItemIdsChanged FINAL)

public:
    explicit MenuCategoryModel(QObject *parent = nullptr);

    MenuItemModel *menuItemModel() const;
    void setMenuItemModel(MenuItemModel *model);

    int category() const;
    void setCategory(int category);

    QList<int> excludedItemIds() const;
    void setExcludedItemIds(const QList<int> &ids);

signals:
    void excludedItemIdsChanged();
    void menuItemModelChanged();
    void categoryChanged();
    void countChanged();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    int m_category = ItemCategory::Beer;
    QList<int> m_excludedItemIds;
};
