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

void CheckRepository::refreshPrimary(qint64 checkId)
{
    const Pointer stored = get(checkId);
    if (!m_database || !stored)
        return;
    const std::optional<Check> check = m_database->guestCheck(checkId);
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
    return m_database ? m_database->insertGuestCheck(entity) : -1;
}

bool CheckRepository::storeUpdate(const Check &entity)
{
    if (!m_database)
        return false;
    const Pointer stored = get(entity.id);
    DatabaseWriteScope scope(*m_database);
    if (!scope.isValid() || !m_database->updateGuestCheck(entity))
        return false;
    // The type is written first: only a beer check has a primary entry
    if (entity.primaryEntryId != stored->primaryEntryId
        && !m_database->setPrimaryEntry(entity.id, entity.primaryEntryId))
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
