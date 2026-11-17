// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QSortFilterProxyModel>
#include <QtQmlIntegration/qqmlintegration.h>

#include <QString>

class Database;
class MenuItemModel;

// The setting that remembers the item id of the beer chosen last (a session without a beer is deleted, SPEC.MD 3.11.1,
// and takes its check with it, so the check cannot be the only place of this memory)
inline QString lastBeerKey()
{
    return QStringLiteral("last_beer");
}

// The beers (category Beer) of the menu, in the order of the menu (by name): the list of the beer selection
// (SPEC.MD 3.8 rule 1). It has the roles of MenuItemModel.
class BeerModel : public QSortFilterProxyModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created in C++")
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    BeerModel(Database *database, MenuItemModel *menuItems, QObject *parent = nullptr);

    // The beer that is selected when the beer selection opens: the last beer used in a beer check by the guest of
    // the current session (the setting `last_beer`, else the newest beer check that still exists); when there is none (never used, or its item was deleted or is not a beer any more), the
    // first beer of the menu. -1 when the menu has no beer.
    Q_INVOKABLE qint64 defaultItemId() const;
    // The row of the beer with the given item id, or -1
    Q_INVOKABLE int indexOfId(qint64 itemId) const;

signals:
    void countChanged();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    Database *m_database;
};
