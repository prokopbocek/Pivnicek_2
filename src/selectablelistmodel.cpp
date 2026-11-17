// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "selectablelistmodel.h"

int SelectableListModel::selectedCount() const
{
    return static_cast<int>(m_selected.size());
}

bool SelectableListModel::allSelected() const
{
    return rowCount() > 0 && m_selected.size() == rowCount();
}

bool SelectableListModel::isSelected(int row) const
{
    return m_selected.contains(idAt(row));
}

void SelectableListModel::toggle(int row)
{
    if (row < 0 || row >= rowCount())
        return;
    const qint64 id = idAt(row);
    if (!m_selected.remove(id))
        m_selected.insert(id);
    emitSelectionChanged({row});
}

void SelectableListModel::selectAll()
{
    const bool deselect = allSelected();
    QList<int> changed;
    for (int row = 0; row < rowCount(); ++row) {
        const qint64 id = idAt(row);
        if (deselect ? m_selected.remove(id) : !m_selected.contains(id))
            changed.append(row);
        if (!deselect)
            m_selected.insert(id);
    }
    emitSelectionChanged(changed);
}

void SelectableListModel::clearSelection()
{
    const QList<int> changed = selectedRows();
    m_selected.clear();
    emitSelectionChanged(changed);
}

QList<int> SelectableListModel::selectedRows() const
{
    QList<int> rows;
    for (int row = 0; row < rowCount(); ++row) {
        if (isSelected(row))
            rows.append(row);
    }
    return rows;
}

QList<int> SelectableListModel::allRows() const
{
    QList<int> rows;
    for (int row = 0; row < rowCount(); ++row)
        rows.append(row);
    return rows;
}

bool SelectableListModel::forgetSelected(qint64 id)
{
    return m_selected.remove(id);
}

void SelectableListModel::keepSelected(const QSet<qint64> &existingIds)
{
    m_selected.intersect(existingIds);
}

void SelectableListModel::emitSelectionChanged(const QList<int> &changedRows)
{
    if (changedRows.isEmpty())
        return;
    for (const int row : changedRows)
        emit dataChanged(index(row), index(row), {SelectedRole});
    emit selectionChanged();
}
