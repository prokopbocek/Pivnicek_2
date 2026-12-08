// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "sessionrepository.h"

#include "database.h"
#include "databasemapping.h"

#include <algorithm>

void SessionRepository::load(Database &database)
{
    m_database = &database;
    QList<Session> sessions;
    QSqlQuery query = database.prepare(DatabaseMapping::sessionSelect() + QStringLiteral(" ORDER BY id"));
    if (database.run(query)) {
        while (query.next())
            sessions.append(DatabaseMapping::readSession(query));
    }
    setContent(sessions);
    emit notifier()->reset();
}

SessionRepository::Pointer SessionRepository::current() const
{
    Pointer found;
    for (const Pointer &session : *this) {
        if (session->state != SessionState::Closed)
            found = session; // in id order: the last one has the highest id
    }
    return found;
}

QList<SessionRepository::Pointer> SessionRepository::closed() const
{
    QList<Pointer> sessions;
    for (const Pointer &session : *this) {
        if (session->state == SessionState::Closed)
            sessions.append(session);
    }
    std::stable_sort(sessions.begin(), sessions.end(), [](const Pointer &a, const Pointer &b) {
        return a->date != b->date ? a->date > b->date : a->id > b->id;
    });
    return sessions;
}

qint64 SessionRepository::storeInsert(const Session &entity)
{
    if (!m_database)
        return -1;
    QSqlQuery query = m_database->prepare(DatabaseMapping::sessionInsert());
    DatabaseMapping::bindSession(query, entity);
    return m_database->runInsert(query);
}

bool SessionRepository::storeUpdate(const Session &entity)
{
    if (!m_database)
        return false;
    QSqlQuery query = m_database->prepare(DatabaseMapping::sessionUpdate());
    DatabaseMapping::bindSession(query, entity);
    query.addBindValue(entity.id);
    return m_database->runChange(query, QStringLiteral("Session %1").arg(entity.id));
}

bool SessionRepository::storeRemove(qint64 id)
{
    if (!m_database)
        return false;
    QSqlQuery query = m_database->prepare(DatabaseMapping::sessionDelete());
    query.addBindValue(id);
    return m_database->runChange(query, QStringLiteral("Session %1").arg(id));
}
