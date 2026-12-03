// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QSortFilterProxyModel>
#include <QtQmlIntegration/qqmlintegration.h>

class CheckModel;

// The standard entries of the current beer check (SPEC.MD 3.14): the entries of CheckModel except the primary entry, in the
// order of the check, with the roles of CheckModel. The list that unfolds under the primary entry shows it. It counts the
// entries ("+" records an addition, "-" takes the last one back) but never removes one: "-" stops at 0 (removing is done in
// the check editing dialog).
class StandardEntryModel : public QSortFilterProxyModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created in C++")
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged FINAL)

public:
    StandardEntryModel(CheckModel *checkModel, QObject *parent = nullptr);

    // The id of the entry that is left out (the primary entry of the check, -1 = none: every entry is shown)
    qint64 primaryEntryId() const { return m_primaryEntryId; }
    void setPrimaryEntryId(qint64 entryId);

    // Add one to / take one from the counter of the entry in the given row of this model. "-" at 0 does nothing (false).
    Q_INVOKABLE bool increment(int row);
    Q_INVOKABLE bool decrement(int row);

signals:
    void countChanged();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    CheckModel *m_checkModel;
    qint64 m_primaryEntryId = -1;
};
