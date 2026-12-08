// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "entry.h"

#include <QAbstractListModel>
#include <QList>
#include <QString>
#include <QStringList>
#include <QtQmlIntegration/qqmlintegration.h>

class SessionController;

// The draft of the check editing dialog (SPEC.MD 3.14): a copy of the entries of the current beer check, of its primary entry and
// of its average beer consumption time that the user changes freely. Nothing reaches the database before apply(); discarding the
// draft (begin() again, or just leaving it) changes nothing. As a model it lists the entries of the draft.
class CheckEditor : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created in C++")
    // The number of entries of the draft
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged FINAL)
    // The average beer consumption time as it is typed (whole minutes, comma or point accepted) and whether it passes the check
    // (1 - 1000); an invalid value blocks apply() and the dialog shows a message
    Q_PROPERTY(QString averageText READ averageText WRITE setAverageText NOTIFY averageTextChanged FINAL)
    Q_PROPERTY(bool averageValid READ averageValid NOTIFY averageTextChanged FINAL)
    // Whether the draft differs from the check: another average, an added or removed entry, another primary entry
    Q_PROPERTY(bool hasChanges READ hasChanges NOTIFY draftChanged FINAL)
    // The ids of the configured items that are on the draft: they cannot be added again
    Q_PROPERTY(QList<int> itemIds READ itemIds NOTIFY draftChanged FINAL)

public:
    // The common roles of an entry shown by EntryDisplay (the same names as CheckModel)
    enum Role {
        IdRole = Qt::UserRole + 1, // the id of the entry of the check; -1 for an entry added in the draft
        CategoryRole,
        NameRole,
        VolumeMlRole,
        AlcoholRole,
        CountRole,
        PrimaryRole,
    };
    Q_ENUM(Role)

    explicit CheckEditor(SessionController *controller, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString averageText() const { return m_averageText; }
    void setAverageText(const QString &text);
    bool averageValid() const;
    bool hasChanges() const;
    QList<int> itemIds() const;

    // Starts the draft from the current beer check (the average shown is the current calculated one, in whole minutes).
    // False when there is no beer check.
    Q_INVOKABLE bool begin();
    // Makes the entry in the row the primary entry of the draft
    Q_INVOKABLE bool setPrimary(int row);
    // Appends the configured item with the given id as a new entry with counter 1. False for an item that is on the draft
    // already (also when it was removed from the check and not from the draft), for food and for an unknown id.
    Q_INVOKABLE bool addItem(qint64 menuItemId);
    // Removes the entry in the row from the draft; the last entry cannot be removed (false). Removing the primary entry makes
    // the first entry the primary one.
    Q_INVOKABLE bool remove(int row);
    // The changes, one text per line, for the confirmation: the new average, the added and the removed entries and the new
    // primary entry
    Q_INVOKABLE QStringList changeSummary() const;
    // Applies the draft to the check (SessionController::applyCheckEdit) and starts a new draft from the result. False (nothing
    // changes) when the average is not valid or the change cannot be stored; true also when there is nothing to change.
    Q_INVOKABLE bool apply();

signals:
    void countChanged();
    void averageTextChanged();
    // The entries, the primary entry or the average of the draft changed
    void draftChanged();

private:
    // The typed average in whole minutes, -1 when it is not valid
    int parsedAverage() const;
    bool averageChanged() const;
    // Whether the draft contains the item
    bool containsItem(qint64 menuItemId) const;

    SessionController *m_controller;
    // The draft: entries of the check (id >= 0) and the added ones (id -1), in the order of the check
    QList<Entry> m_entries;
    int m_primaryRow = 0;
    // The check as the draft started
    QList<Entry> m_original;
    qint64 m_originalPrimaryId = -1;
    int m_originalAverage = 0;
    QString m_averageText;
};
