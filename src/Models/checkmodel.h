// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "entry.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQmlIntegration/qqmlintegration.h>

#include <memory>

// The entries of one check (the check of the current session), in the order they were added. The roles are the common roles of
// an entry shown by EntryDisplay (entryId, category, name, volumeMl, alcohol, count, primary). It shows the entries of the entry
// repository and follows its notifications. Every change is written through the repository at once, with the addition record of
// the entry (SPEC.MD 3.14): a new entry and every "+" make one, "-" deletes the last.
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
        PrimaryRole, // whether the entry is the primary entry of its (beer) check
    };
    Q_ENUM(Role)

    explicit CheckModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Appends a new row (counter 1, with its first addition record) from the configured item (it follows the item while the check is open). The same item can
    // be added many times to a standard check; a beer check refuses a duplicate and food (EntryRepository).
    Q_INVOKABLE bool addMenuItem(qint64 menuItemId);
    Q_INVOKABLE bool increment(int row);
    // Decrements the counter; on an entry that already has counter 0 the entry is removed from the check
    Q_INVOKABLE bool decrement(int row);
    Q_INVOKABLE bool remove(int row);

    // The check whose entries the model shows (-1 = none); the current check at start
    qint64 checkId() const { return m_checkId; }
    void setCheckId(qint64 checkId);
    // Reads the entries of the check from the repository again
    void reload();

signals:
    void countChanged();

private:
    bool setCounter(int row, int count);
    int rowOfEntry(qint64 entryId) const;
    // Reads the primary entry of the check again and announces the PrimaryRole of the rows that changed
    void refreshPrimary();
    void entryAdded(qint64 entryId);
    void entryChanged(qint64 entryId);
    void entryRemoved(qint64 entryId);

    qint64 m_checkId = -1;
    qint64 m_primaryEntryId = -1;
    QList<std::shared_ptr<const Entry>> m_entries;
};
