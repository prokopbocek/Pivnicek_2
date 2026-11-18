// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "beerhistorymodel.h"

#include "numberformat.h"

#include <QDateTime>

BeerHistoryModel::BeerHistoryModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

QString BeerHistoryModel::format(qint64 msSinceEpoch)
{
    return NumberFormat::formatDateTime(QDateTime::fromMSecsSinceEpoch(msSinceEpoch), false);
}

QString BeerHistoryModel::formatDatePart(qint64 msSinceEpoch)
{
    return NumberFormat::formatDate(QDateTime::fromMSecsSinceEpoch(msSinceEpoch).date());
}

QString BeerHistoryModel::formatTimePart(qint64 msSinceEpoch)
{
    return QDateTime::fromMSecsSinceEpoch(msSinceEpoch).time().toString(QStringLiteral("HH:mm"));
}

bool BeerHistoryModel::isOtherDay(qint64 msSinceEpoch, qint64 olderMsSinceEpoch)
{
    return QDateTime::fromMSecsSinceEpoch(msSinceEpoch).date() != QDateTime::fromMSecsSinceEpoch(olderMsSinceEpoch).date();
}

int BeerHistoryModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant BeerHistoryModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};
    const qint64 time = m_times.at(index.row());
    switch (role) {
    case TimeRole:
        return QDateTime::fromMSecsSinceEpoch(time);
    case TextRole:
        return format(time);
    case DateTextRole:
        return formatDatePart(time);
    case TimeTextRole:
        return formatTimePart(time);
    case NewDayRole:
        return index.row() + 1 < m_times.size() && isOtherDay(time, m_times.at(index.row() + 1));
    default:
        return {};
    }
}

QHash<int, QByteArray> BeerHistoryModel::roleNames() const
{
    return {
        {TimeRole, "time"},
        {TextRole, "text"},
        {DateTextRole, "dateText"},
        {TimeTextRole, "timeText"},
        {NewDayRole, "newDay"},
    };
}

void BeerHistoryModel::setTimes(const QList<qint64> &oldestFirst)
{
    beginResetModel();
    m_times.assign(oldestFirst.crbegin(), oldestFirst.crend());
    endResetModel();
    emit countChanged(); // the newest text may have changed even when the count did not
}

void BeerHistoryModel::refreshTexts()
{
    if (!m_times.isEmpty())
        emit dataChanged(index(0), index(m_times.size() - 1), {TextRole, DateTextRole});
    emit countChanged();
}

void BeerHistoryModel::addNewest(qint64 msSinceEpoch)
{
    beginInsertRows(QModelIndex(), 0, 0);
    m_times.prepend(msSinceEpoch);
    endInsertRows();
    emit countChanged();
}

void BeerHistoryModel::removeNewest()
{
    if (m_times.isEmpty())
        return;
    beginRemoveRows(QModelIndex(), 0, 0);
    m_times.removeFirst();
    endRemoveRows();
    emit countChanged();
}
