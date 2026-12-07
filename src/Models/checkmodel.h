// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "item.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQmlIntegration/qqmlintegration.h>

class Database;

// The entries of one check (the check of the current session), in the order they were added. Every change is written
// to the database at once, with the addition record of the entry (SPEC.MD 3.14): a new entry and every "+" make one, "-"
// deletes the last.
class CheckModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created in C++")
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        MenuItemIdRole, // -1 when the configured item was deleted
        CategoryRole,
        NameRole,
        PriceRole,
        VolumeMlRole,
        AlcoholRole,
        CountRole,
    };
    Q_ENUM(Role)

    explicit CheckModel(Database *database, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Appends a new row (counter 1, with its first addition record) with a snapshot of the configured item. The same item can
    // be added many times to a standard check; a beer check refuses a duplicate and food (Database::insertCheckEntry).
    Q_INVOKABLE bool addMenuItem(qint64 menuItemId);
    Q_INVOKABLE bool increment(int row);
    // Decrements the counter; on an entry that already has counter 0 the entry is removed from the check
    Q_INVOKABLE bool decrement(int row);
    Q_INVOKABLE bool remove(int row);

    // The check whose entries the model shows (-1 = none); the current check at start
    qint64 checkId() const { return m_checkId; }
    void setCheckId(qint64 checkId);
    // Reloads everything from the database
    void reload();

public slots:
    // To be connected to MenuItemModel::itemRemoved
    void forgetMenuItem(qint64 menuItemId);

signals:
    void countChanged();

private:
    bool setCounter(int row, int count);

    Database *m_database;
    qint64 m_checkId = -1;
    QList<CheckEntryData> m_entries;
};
