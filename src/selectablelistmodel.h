// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QSet>
#include <QtQmlIntegration/qqmlintegration.h>

// The selection of the selection mode (SPEC.MD 3.11.3) shared by the models of the Sessions and the Locations screens:
// a set of row ids that is not stored anywhere and is gone with the model. The rows are identified by their ids, so a
// re-sorting does not lose the selection. A derived model gives the id of a row (idAt()), returns the selection from
// data() for SelectedRole and calls the protected functions when its rows are removed or reloaded.
class SelectableListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(int selectedCount READ selectedCount NOTIFY selectionChanged)
    // True when every row is selected (never with an empty list)
    Q_PROPERTY(bool allSelected READ allSelected NOTIFY selectionChanged)

public:
    // The role of the selection state of a row, role name "selected" (derived models add it to roleNames())
    enum SelectionRole {
        SelectedRole = Qt::UserRole + 100,
    };

    using QAbstractListModel::QAbstractListModel;

    int selectedCount() const;
    bool allSelected() const;
    // Selects the row, or deselects it when it is selected. Does nothing for a row out of range.
    Q_INVOKABLE void toggle(int row);
    // Selects all rows; when all of them are selected already, deselects all of them
    Q_INVOKABLE void selectAll();
    Q_INVOKABLE void clearSelection();

signals:
    void selectionChanged();

protected:
    // The id of the row (unique in the model), -1 when out of range
    virtual qint64 idAt(int row) const = 0;

    bool isSelected(int row) const;
    // The selected rows, ascending
    QList<int> selectedRows() const;
    // All rows, ascending
    QList<int> allRows() const;
    // Forgets the id of a removed row; true when it was selected (the caller emits selectionChanged())
    bool forgetSelected(qint64 id);
    // Keeps only the ids that are still in the model (after a reload)
    void keepSelected(const QSet<qint64> &existingIds);

private:
    void emitSelectionChanged(const QList<int> &changedRows);

    QSet<qint64> m_selected;
};
