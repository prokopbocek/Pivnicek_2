// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "sessionmodel.h"

#include "database.h"
#include "variantconversion.h"

#include <QDate>

#include <algorithm>

SessionModel::SessionModel(Database *database, QObject *parent)
    : SelectableListModel(parent)
    , m_database(database)
{
    reload();
}

int SessionModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_rows.size());
}

QVariant SessionModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size())
        return {};
    const Row &row = m_rows.at(index.row());
    switch (role) {
    case IdRole:
        return row.session.id;
    case NameRole:
        return row.session.name;
    case DateRole:
        return row.session.date;
    case LocationRole:
        return row.session.address;
    case BeerCheckRole:
        return row.beerCheck;
    case CountRole:
        return row.count;
    case BeerNameRole:
        return row.beer ? row.beer->name : QString();
    case BeerVolumeMlRole:
        return row.beer ? VariantConversion::toVariant(row.beer->volumeMl) : QVariant();
    case BeerAlcoholRole:
        return row.beer ? VariantConversion::toVariant(row.beer->alcohol) : QVariant();
    case BeerCategoryRole:
        return row.beer ? static_cast<int>(row.beer->category) : static_cast<int>(ItemCategory::Beer);
    case MoreEntriesRole:
        return row.moreEntries;
    case SelectedRole:
        return isSelected(index.row());
    default:
        return {};
    }
}

QHash<int, QByteArray> SessionModel::roleNames() const
{
    return {
        {IdRole, "sessionId"}, // not "id": that is a reserved word in QML delegates
        {NameRole, "name"},
        {DateRole, "sessionDate"},
        {LocationRole, "location"},
        {BeerCheckRole, "beerCheck"},
        {CountRole, "count"},
        {BeerNameRole, "beerName"},
        {BeerVolumeMlRole, "beerVolumeMl"},
        {BeerAlcoholRole, "beerAlcohol"},
        {BeerCategoryRole, "beerCategory"},
        {MoreEntriesRole, "moreEntries"},
        {SelectedRole, "selected"},
    };
}

int SessionModel::validate(const QString &name, const QString &date) const
{
    int invalid = 0;
    if (name.trimmed().isEmpty())
        invalid |= NameInvalid;
    if (!QDate::fromString(date.trimmed(), Qt::ISODate).isValid())
        invalid |= DateInvalid;
    return invalid;
}

bool SessionModel::updateSession(qint64 id, const QString &name, const QString &date, const QString &location)
{
    const int row = indexOfId(id);
    if (row < 0 || validate(name, date) != 0)
        return false;

    Session session = m_rows.at(row).session;
    session.name = name.trimmed();
    session.date = QDate::fromString(date.trimmed(), Qt::ISODate);
    session.address = location.trimmed();
    if (!m_database->updateSession(session)) {
        qWarning("Cannot save the session: %s", qPrintable(m_database->lastError()));
        return false;
    }

    // The date can move the session to another place of the list
    beginResetModel();
    m_rows[row].session = session;
    std::sort(m_rows.begin(), m_rows.end(), newer);
    endResetModel();
    return true;
}

bool SessionModel::removeSession(qint64 id)
{
    const int row = indexOfId(id);
    if (row < 0)
        return false;
    if (!m_database->removeSession(id)) {
        qWarning("Cannot delete the session: %s", qPrintable(m_database->lastError()));
        return false;
    }
    const bool wasSelected = forgetSelected(id);
    beginRemoveRows({}, row, row);
    m_rows.removeAt(row);
    endRemoveRows();
    emit countChanged();
    if (wasSelected)
        emit selectionChanged();
    return true;
}

bool SessionModel::removeSelected()
{
    const QList<int> rows = selectedRows();
    return !rows.isEmpty() && removeRows(rows);
}

bool SessionModel::removeAll()
{
    const QList<int> rows = allRows();
    return !rows.isEmpty() && removeRows(rows);
}

bool SessionModel::removeRows(const QList<int> &rows)
{
    // One change: when a write fails nothing is deleted
    if (!m_database->beginTransaction())
        return false;
    for (const int row : rows) {
        if (!m_database->removeSession(m_rows.at(row).session.id)) {
            qWarning("Cannot delete the sessions: %s", qPrintable(m_database->lastError()));
            m_database->rollbackTransaction();
            return false;
        }
    }
    if (!m_database->commitTransaction()) {
        m_database->rollbackTransaction();
        return false;
    }

    for (auto it = rows.crbegin(); it != rows.crend(); ++it) {
        forgetSelected(m_rows.at(*it).session.id);
        beginRemoveRows({}, *it, *it);
        m_rows.removeAt(*it);
        endRemoveRows();
    }
    emit countChanged();
    emit selectionChanged();
    return true;
}

qint64 SessionModel::idAt(int row) const
{
    return row >= 0 && row < m_rows.size() ? m_rows.at(row).session.id : -1;
}

QVariantMap SessionModel::get(int row) const
{
    QVariantMap map;
    if (row < 0 || row >= m_rows.size())
        return map;
    const QHash<int, QByteArray> names = roleNames();
    for (auto it = names.cbegin(); it != names.cend(); ++it)
        map.insert(QString::fromLatin1(it.value()), data(index(row), it.key()));
    return map;
}

int SessionModel::indexOfId(qint64 id) const
{
    for (int row = 0; row < m_rows.size(); ++row) {
        if (m_rows.at(row).session.id == id)
            return row;
    }
    return -1;
}

QVariantList SessionModel::entries(qint64 id) const
{
    QVariantList result;
    const int row = indexOfId(id);
    if (row < 0)
        return result;
    for (const Entry &entry : m_database->checkEntries(m_rows.at(row).checkId)) {
        if (entry.count <= 0)
            continue;
        QVariantMap map = VariantConversion::toVariantMap(entry.item, entry.itemId);
        map.insert(QStringLiteral("count"), entry.count);
        result.append(map);
    }
    return result;
}

double SessionModel::total(qint64 id) const
{
    double total = 0;
    const int row = indexOfId(id);
    if (row < 0)
        return total;
    for (const Entry &entry : m_database->checkEntries(m_rows.at(row).checkId)) {
        if (entry.count > 0 && entry.item.price && *entry.item.price > 0)
            total += *entry.item.price * entry.count;
    }
    return total;
}

void SessionModel::reload()
{
    QList<Row> rows;
    for (const Session &session : m_database->closedSessions()) {
        Row row;
        row.session = session;
        if (const std::optional<Check> check = m_database->guestCheckOf(session.id, session.guestId)) {
            row.checkId = check->id;
            row.beerCheck = check->type == CheckType::Beer;
            const QList<Entry> entries = m_database->checkEntries(check->id);
            int primaryCount = 0;
            for (const Entry &entry : entries) {
                if (row.beerCheck && entry.id == check->primaryEntryId) {
                    row.beer = entry.item;
                    primaryCount = entry.count;
                }
            }
            row.count = row.beerCheck ? primaryCount : static_cast<int>(entries.size());
            row.moreEntries = row.beerCheck ? qMax(0, static_cast<int>(entries.size()) - 1) : 0;
        }
        rows.append(row);
    }

    // Only sessions that are still listed can stay selected
    QSet<qint64> ids;
    for (const Row &row : rows)
        ids.insert(row.session.id);
    keepSelected(ids);

    beginResetModel();
    m_rows = rows;
    endResetModel();
    emit countChanged();
    emit selectionChanged();
}

bool SessionModel::newer(const Row &a, const Row &b)
{
    if (a.session.date != b.session.date)
        return a.session.date > b.session.date;
    return a.session.id > b.session.id;
}
