// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "sessionmodel.h"

#include "checkcalculationservice.h"
#include "repositories.h"
#include "variantconversion.h"

#include <QDate>

#include <algorithm>

SessionModel::SessionModel(QObject *parent)
    : SelectableListModel(parent)
{
    reload();

    // The list follows the sessions of the repository: a session that is closed (or a closed one that is changed or removed)
    // shows at once. The entries of a closed session do not change.
    Repositories &repositories = Repositories::instance();
    connect(repositories.sessions().notifier(), &RepositoryNotifier::changed, this, &SessionModel::sessionChanged);
    connect(repositories.sessions().notifier(), &RepositoryNotifier::removed, this, &SessionModel::sessionRemoved);
    connect(repositories.sessions().notifier(), &RepositoryNotifier::reset, this, &SessionModel::reload);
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
    if (!Repositories::instance().sessions().update(session)) {
        qWarning("Cannot save the session");
        return false;
    }
    // The model has been reloaded by the notification of the repository
    return true;
}

bool SessionModel::removeSession(qint64 id)
{
    const int row = indexOfId(id);
    if (row < 0)
        return false;
    if (!Repositories::instance().sessions().remove(id)) {
        qWarning("Cannot delete the session");
        return false;
    }
    // The row has been removed by the notification of the repository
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
    // One change: when a write fails nothing is deleted. The rows are removed by the notifications of the repository.
    QList<qint64> ids;
    for (const int row : rows)
        ids.append(m_rows.at(row).session.id);
    Repositories &repositories = Repositories::instance();
    Repositories::Transaction transaction = repositories.transaction();
    if (!transaction.isActive())
        return false;
    for (const qint64 id : std::as_const(ids)) {
        if (!repositories.sessions().remove(id)) {
            qWarning("Cannot delete the sessions"); // the transaction is rolled back
            return false;
        }
    }
    if (!transaction.commit())
        return false;
    emit selectionChanged();
    return true;
}

void SessionModel::sessionChanged(qint64 id)
{
    // Only the closed sessions are listed: a session that was closed (or a listed one that changed) is read again
    const std::shared_ptr<const Session> session = Repositories::instance().sessions().get(id);
    if (session && (session->state == SessionState::Closed || indexOfId(id) >= 0))
        reload();
}

void SessionModel::sessionRemoved(qint64 id)
{
    const int row = indexOfId(id);
    if (row < 0)
        return;
    const bool wasSelected = forgetSelected(id);
    beginRemoveRows({}, row, row);
    m_rows.removeAt(row);
    endRemoveRows();
    emit countChanged();
    if (wasSelected)
        emit selectionChanged();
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
    const qint64 checkId = m_rows.at(row).checkId;
    const std::shared_ptr<const Check> check = Repositories::instance().checks().get(checkId);
    for (const std::shared_ptr<const Entry> &entry : Repositories::instance().entries().ofCheck(checkId)) {
        if (entry->count <= 0)
            continue;
        result.append(QVariantMap{
            {QStringLiteral("entryId"), entry->id},
            {QStringLiteral("category"), static_cast<int>(entry->item.category)},
            {QStringLiteral("name"), entry->item.name},
            {QStringLiteral("volumeMl"), VariantConversion::toVariant(entry->item.volumeMl)},
            {QStringLiteral("alcohol"), VariantConversion::toVariant(entry->item.alcohol)},
            {QStringLiteral("count"), entry->count},
            {QStringLiteral("primary"), check && entry->id == check->primaryEntryId},
        });
    }
    return result;
}

double SessionModel::total(qint64 id) const
{
    const int row = indexOfId(id);
    if (row < 0)
        return 0;
    QList<Entry> entries;
    for (const std::shared_ptr<const Entry> &entry : Repositories::instance().entries().ofCheck(m_rows.at(row).checkId))
        entries.append(*entry);
    return CheckCalculationService::total(entries);
}

void SessionModel::reload()
{
    QList<Row> rows;
    Repositories &repositories = Repositories::instance();
    for (const std::shared_ptr<const Session> &session : repositories.sessions().closed()) {
        Row row;
        row.session = *session;
        if (const std::shared_ptr<const Check> check = repositories.checks().of(session->id, session->guestId)) {
            row.checkId = check->id;
            row.beerCheck = check->type == CheckType::Beer;
            const QList<std::shared_ptr<const Entry>> entries = repositories.entries().ofCheck(check->id);
            int primaryCount = 0;
            for (const std::shared_ptr<const Entry> &entry : entries) {
                if (row.beerCheck && entry->id == check->primaryEntryId) {
                    row.beer = entry->item;
                    primaryCount = entry->count;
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
