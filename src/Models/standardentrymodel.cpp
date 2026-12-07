// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "standardentrymodel.h"

#include "checkmodel.h"

StandardEntryModel::StandardEntryModel(CheckModel *checkModel, QObject *parent)
    : QSortFilterProxyModel(parent)
    , m_checkModel(checkModel)
{
    setSourceModel(checkModel);
    // The rows are never sorted; the roles are looked up by number
    setFilterRole(CheckModel::IdRole);

    connect(this, &QAbstractItemModel::rowsInserted, this, &StandardEntryModel::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &StandardEntryModel::countChanged);
    connect(this, &QAbstractItemModel::modelReset, this, &StandardEntryModel::countChanged);
    connect(this, &QAbstractItemModel::layoutChanged, this, &StandardEntryModel::countChanged);
}

void StandardEntryModel::setPrimaryEntryId(qint64 entryId)
{
    if (entryId == m_primaryEntryId)
        return;
    beginFilterChange();
    m_primaryEntryId = entryId;
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
    emit countChanged();
}

bool StandardEntryModel::increment(int row)
{
    const QModelIndex source = mapToSource(index(row, 0));
    return source.isValid() && m_checkModel->increment(source.row());
}

bool StandardEntryModel::decrement(int row)
{
    const QModelIndex source = mapToSource(index(row, 0));
    // At 0 the entry stays: CheckModel::decrement would remove it
    if (!source.isValid() || m_checkModel->data(source, CheckModel::CountRole).toInt() <= 0)
        return false;
    return m_checkModel->decrement(source.row());
}

bool StandardEntryModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    const QModelIndex entry = sourceModel()->index(sourceRow, 0, sourceParent);
    return sourceModel()->data(entry, CheckModel::IdRole).toLongLong() != m_primaryEntryId;
}
