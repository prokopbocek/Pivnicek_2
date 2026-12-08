// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "location.h"
#include "selectablelistmodel.h"

#include <QCollator>
#include <QList>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

// The locations (SPEC.MD 3.12): the names of the pubs, sorted by name. A name is required and unique (case-insensitive).
// Deleting or renaming a location never changes a session: the session keeps the location as text.
// It shows the content of the location repository (Repositories::instance()) and follows its notifications; every change is made
// by writing to the repository.
// The selection of the selection mode of the Locations screen (SPEC.MD 3.11.3) is kept by the base class.
class LocationModel : public SelectableListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created in C++")
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        NameRole,
    };
    Q_ENUM(Role)

    // Bit flags returned by validate()
    enum InvalidField {
        NameMissing = 1, // empty after trimming
        NameTaken = 2,   // another location has this name (case-insensitive)
    };
    Q_ENUM(InvalidField)

    explicit LocationModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Checks a name for a new location, or for the location with id `ignoredId` (to rename it: its own name is not a
    // duplicate). Returns 0 when it is valid, otherwise the InvalidField flags.
    Q_INVOKABLE int validate(const QString &name, qint64 ignoredId = -1) const;

    // Adds a location. Returns its id, or -1 when the name is not valid or the write failed.
    Q_INVOKABLE qint64 add(const QString &name);
    // Renames the location; false when the name is not valid, there is no such location or the write failed
    Q_INVOKABLE bool rename(qint64 id, const QString &name);
    Q_INVOKABLE bool remove(qint64 id);
    // Deletes the selected locations in one change (nothing is deleted when the write fails) and clears the selection.
    // False when nothing is selected or the write failed.
    Q_INVOKABLE bool removeSelected();
    // Deletes all locations in one change. False when there are none or the write failed.
    Q_INVOKABLE bool removeAll();

    // The location at the given row as a map with the role names as keys (empty when out of range)
    Q_INVOKABLE QVariantMap get(int row) const;
    Q_INVOKABLE int indexOfId(qint64 id) const;
    // The location a session start offers (3.12): the one chosen by the previous start, or the first one when there is
    // none or it was deleted; -1 when there are no locations
    Q_INVOKABLE qint64 defaultLocationId() const;

signals:
    void countChanged();

protected:
    qint64 idAt(int row) const override;

private:
    // Reads everything from the repository again (keeps the selection of the locations that are still there)
    void reload();
    // The reactions to the notifications of the repository
    void locationAdded(qint64 id);
    void locationChanged(qint64 id);
    void locationRemoved(qint64 id);
    bool lessThan(const Location &a, const Location &b) const;
    // The row a location would have among the others, ignoring the row `ignoredRow`
    int sortedRow(const Location &location, int ignoredRow = -1) const;
    // Deletes the locations at the given rows (ascending, valid) in one change
    bool removeRows(const QList<int> &rows);

    QList<Location> m_locations;
    QCollator m_collator;
};
