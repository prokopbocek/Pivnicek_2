// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QtQmlIntegration/qqmlintegration.h>

// The beer records of the current beer check, newest first (SPEC.MD 3.14 "Beer history", 3.17 point 7). The roles are
// `time` (the QDateTime), `text` (the date and the time without seconds), `dateText` (the date in the language of the
// application), `timeText` (HH:mm) and `newDay` (the date differs from the date of the previous, older record; false for
// the oldest record). The days are the days of the local time. The model is kept up to date by SessionController.
class BeerHistoryModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created in C++")
    Q_PROPERTY(int count READ count NOTIFY countChanged FINAL)
    // The text of the last record, empty when there is none
    Q_PROPERTY(QString newestText READ newestText NOTIFY countChanged FINAL)
    // The time of the last record in milliseconds since the epoch, -1 when there is none
    Q_PROPERTY(qint64 newestTime READ newestTime NOTIFY countChanged FINAL)

public:
    enum Role {
        TimeRole = Qt::UserRole + 1,
        TextRole,
        DateTextRole,
        TimeTextRole,
        NewDayRole,
    };

    explicit BeerHistoryModel(QObject *parent = nullptr);

    int count() const { return static_cast<int>(m_times.size()); }
    QString newestText() const { return m_times.isEmpty() ? QString() : format(m_times.first()); }
    qint64 newestTime() const { return m_times.isEmpty() ? -1 : m_times.first(); }
    // All record times in the order in which the beers were added (oldest first)
    QList<qint64> timesOldestFirst() const { return QList<qint64>(m_times.crbegin(), m_times.crend()); }
    // The date and the time (no seconds) of a time, for the accessible name
    static QString format(qint64 msSinceEpoch);
    // The date part (in the language of the application) and the time part (HH:mm) of a time
    static QString formatDatePart(qint64 msSinceEpoch);
    static QString formatTimePart(qint64 msSinceEpoch);
    // Whether the two times are on different days of the local time
    static bool isOtherDay(qint64 msSinceEpoch, qint64 olderMsSinceEpoch);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Replaces all records; the times are in the order in which the beers were added (oldest first)
    void setTimes(const QList<qint64> &oldestFirst);
    // The language changed: the date texts of the records are formatted again
    void refreshTexts();
    // A beer was added now
    void addNewest(qint64 msSinceEpoch);
    // The last beer was taken back; does nothing when there is no record
    void removeNewest();

signals:
    void countChanged();

private:
    // Newest first, so a row is a row of the list
    QList<qint64> m_times;
};
