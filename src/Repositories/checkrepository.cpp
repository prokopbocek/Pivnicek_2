// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "checkrepository.h"

#include "database.h"
#include "databasemapping.h"
#include "databasewritescope.h"

void CheckRepository::load(Database &database)
{
    m_database = &database;
    QList<Check> checks;
    QSqlQuery query = database.prepare(DatabaseMapping::checkSelect() + QStringLiteral(" ORDER BY id"));
    if (database.run(query)) {
        while (query.next())
            checks.append(DatabaseMapping::readCheck(query));
    }
    setContent(checks);
    emit notifier()->reset();
}

QList<CheckRepository::Pointer> CheckRepository::ofSession(qint64 sessionId) const
{
    QList<Pointer> checks;
    for (const Pointer &check : *this) {
        if (check->sessionId == sessionId)
            checks.append(check);
    }
    return checks;
}

CheckRepository::Pointer CheckRepository::of(qint64 sessionId, qint64 guestId) const
{
    for (const Pointer &check : *this) {
        if (check->sessionId == sessionId && check->guestId == guestId)
            return check;
    }
    return Pointer();
}

std::optional<Check> CheckRepository::readStored(qint64 id) const
{
    QSqlQuery query = m_database->prepare(DatabaseMapping::checkSelect() + QStringLiteral(" WHERE id = ?"));
    query.addBindValue(id);
    if (!m_database->run(query) || !query.next())
        return std::nullopt;
    return DatabaseMapping::readCheck(query);
}

bool CheckRepository::writePrimaryEntry(qint64 checkId, qint64 entryId)
{
    QSqlQuery query = m_database->prepare(QStringLiteral(
        "UPDATE guest_check SET primary_entry_id = ? WHERE id = ? AND type = ? "
        "AND EXISTS (SELECT 1 FROM check_entry WHERE id = ? AND check_id = ?)"));
    query.addBindValue(entryId);
    query.addBindValue(checkId);
    query.addBindValue(static_cast<int>(CheckType::Beer));
    query.addBindValue(entryId);
    query.addBindValue(checkId);
    if (!m_database->run(query))
        return false;
    if (query.numRowsAffected() != 1)
        return m_database->fail(QStringLiteral("Entry %1 is not an entry of the beer check %2").arg(entryId).arg(checkId));
    return true;
}

void CheckRepository::refreshPrimary(qint64 checkId)
{
    const Pointer stored = get(checkId);
    if (!m_database || !stored)
        return;
    const std::optional<Check> check = readStored(checkId);
    if (check && check->primaryEntryId != stored->primaryEntryId)
        refresh(*check);
}

void CheckRepository::discardOfSession(qint64 sessionId)
{
    for (const Pointer &check : ofSession(sessionId))
        discard(check->id);
}

qint64 CheckRepository::storeInsert(const Check &entity)
{
    if (!m_database)
        return -1;
    QSqlQuery query = m_database->prepare(DatabaseMapping::checkInsert());
    DatabaseMapping::bindCheck(query, entity);
    return m_database->runInsert(query);
}

bool CheckRepository::storeUpdate(const Check &entity)
{
    if (!m_database)
        return false;
    const Pointer stored = get(entity.id);
    DatabaseWriteScope scope(*m_database);
    if (!scope.isValid())
        return false;
    QSqlQuery query = m_database->prepare(DatabaseMapping::checkUpdate());
    DatabaseMapping::bindCheckUpdate(query, entity);
    if (!m_database->runChange(query, QStringLiteral("Check %1").arg(entity.id)))
        return false;
    // The type is written first: only a beer check has a primary entry
    if (entity.primaryEntryId != stored->primaryEntryId && !writePrimaryEntry(entity.id, entity.primaryEntryId))
        return false;
    return scope.commit();
}

bool CheckRepository::storeRemove(qint64 id)
{
    if (!m_database)
        return false;
    QSqlQuery query = m_database->prepare(DatabaseMapping::checkDelete());
    query.addBindValue(id);
    return m_database->runChange(query, QStringLiteral("Check %1").arg(id));
}

void CheckRepository::prepareStored(Check &entity)
{
    // The primary entry is given by the first entry of a beer check, never by the caller of add()
    entity.primaryEntryId = -1;
}
