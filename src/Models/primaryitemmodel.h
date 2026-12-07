// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "item.h"

#include <QSortFilterProxyModel>
#include <QtQmlIntegration/qqmlintegration.h>

#include <QString>

class Database;
class MenuItemModel;

// The setting that remembers the item id of the primary item chosen last when a beer check was started (a session without
// a beer is deleted, SPEC.MD 3.11.1, and takes its check with it, so the check cannot be the only place of this memory)
inline QString lastBeerKey()
{
    return QStringLiteral("last_beer");
}

// The items a beer check offers as its primary item (SPEC.MD 3.8 rule 1): the beers, drinks and wines of the menu. The list
// shows the items of one category (the category toolbar of the selection dialog, `category`); `defaultItemId()` and
// `offeredCount` look at all three. The order of the menu (SPEC.MD 3.11 point 4) is kept. It has the roles of MenuItemModel.
class PrimaryItemModel : public QSortFilterProxyModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created in C++")
    // The category whose items are listed (an ItemCategory value; beer by default)
    Q_PROPERTY(int category READ category WRITE setCategory NOTIFY categoryChanged FINAL)
    // The number of items of the selected category
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged FINAL)
    // The number of items of all the categories a beer check offers; 0 = the menu has to be configured first
    Q_PROPERTY(int offeredCount READ offeredCount NOTIFY offeredCountChanged FINAL)

public:
    PrimaryItemModel(Database *database, MenuItemModel *menuItems, QObject *parent = nullptr);

    // Whether a beer check can have an item of the category (beer, drink, wine; not food)
    Q_INVOKABLE static bool offersCategory(int category);

    int category() const { return m_category; }
    void setCategory(int category);
    int offeredCount() const;

    // The item that is selected when the selection opens: the primary item used last by the guest of the current session (the
    // setting `last_beer`, else the newest beer check that still has a primary item that exists); when there is none (never
    // used, or its item was deleted or is food now), the first item of the first non-empty of the categories beer, drink,
    // wine. -1 when the menu has no such item.
    Q_INVOKABLE qint64 defaultItemId() const;
    // The category of the default item (beer when there is none)
    Q_INVOKABLE int defaultCategory() const;
    // The row of the item with the given id in the list of the selected category, or -1
    Q_INVOKABLE int indexOfId(qint64 itemId) const;

signals:
    void categoryChanged();
    void countChanged();
    void offeredCountChanged();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    // The category of the offered item with the given id, -1 when the menu has no such item or it is not offered
    int offeredCategoryOf(qint64 itemId) const;

    Database *m_database;
    int m_category = ItemCategory::Beer;
};
