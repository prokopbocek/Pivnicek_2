// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "item.h"
#include "session.h"

#include <QAbstractListModel>
#include <QList>
#include <QSet>
#include <QVariantList>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

#include <optional>

class Database;

// The closed sessions, newest first (by date, then by creation), each with the data for its summary: the beer and the
// number of beers of a beer check, the number of entries of a standard check (SPEC.MD 3.9). The name, the date and the
// address can be edited and a session can be deleted with its check; the contents of a closed session cannot be changed
// (question Q13). The session that is not closed is not listed.
// The model also keeps the selection of the selection mode of the Sessions screen (SPEC.MD 3.11.3): a set of session ids
// that is not stored anywhere and is gone with the model.
class SessionModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created in C++")
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(int selectedCount READ selectedCount NOTIFY selectionChanged)
    // True when every row is selected (never with an empty list)
    Q_PROPERTY(bool allSelected READ allSelected NOTIFY selectionChanged)

public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        NameRole,
        DateRole,       // QDate
        AddressRole,    // empty when there is none
        BeerCheckRole,  // true for a beer check, false for a standard check
        CountRole,      // beer check: the number of beers; standard check: the number of entries
        BeerNameRole,   // beer check: the name of the beer, empty when none was chosen
        BeerVolumeMlRole,
        BeerAlcoholRole,
        SelectedRole,   // true while the row is selected
    };
    Q_ENUM(Role)

    // Bit flags returned by validate()
    enum InvalidField {
        NameInvalid = 1,
        DateInvalid = 2,
    };
    Q_ENUM(InvalidField)

    explicit SessionModel(Database *database, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Checks the values of the session dialog. Returns 0 when they are valid, otherwise the InvalidField flags of the
    // wrong values. The name must not be empty; the date is text in the form yyyy-mm-dd; the address is optional.
    Q_INVOKABLE int validate(const QString &name, const QString &date) const;

    // Same parameters as validate() plus the address. Stores the values in the closed session with the given id.
    // Returns false when they are not valid, there is no such closed session or the database write failed.
    Q_INVOKABLE bool updateSession(qint64 id, const QString &name, const QString &date, const QString &address);
    // Deletes the closed session with its check and entries
    Q_INVOKABLE bool removeSession(qint64 id);

    // Selection (the rows are identified by the ids of the sessions, so a re-sorting does not lose it)
    int selectedCount() const;
    bool allSelected() const;
    // Selects the row, or deselects it when it is selected. Does nothing for a row out of range.
    Q_INVOKABLE void toggle(int row);
    // Selects all rows; when all of them are selected already, deselects all of them
    Q_INVOKABLE void selectAll();
    Q_INVOKABLE void clearSelection();
    // Deletes the selected sessions with their checks in one change (nothing is deleted when the write fails) and
    // clears the selection. False when nothing is selected or the write failed.
    Q_INVOKABLE bool removeSelected();
    // Deletes all closed sessions with their checks in one change. False when there are none or the write failed.
    Q_INVOKABLE bool removeAll();

    // The session at the given row as a map with the role names as keys (empty when out of range)
    Q_INVOKABLE QVariantMap get(int row) const;
    Q_INVOKABLE int indexOfId(qint64 id) const;
    // The entries of the standard check of the session as maps {name, category, volumeMl, alcohol, count}, in the
    // order of the check (empty for a beer check)
    Q_INVOKABLE QVariantList entries(qint64 id) const;

    // Reloads everything from the database. Also called when a session is closed.
    void reload();

signals:
    void countChanged();
    void selectionChanged();

private:
    struct Row
    {
        Session session;
        qint64 checkId = -1;
        bool beerCheck = false;
        int count = 0;
        std::optional<MenuItemData> beer;
    };

    static bool newer(const Row &a, const Row &b);

    // Deletes the sessions at the given rows (ascending, valid) from the database and from the list
    bool removeRows(const QList<int> &rows);
    void emitSelectionChanged(const QList<int> &changedRows);

    Database *m_database;
    QList<Row> m_rows;
    QSet<qint64> m_selected;
};
