// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "locationrepository.h"

#include "database.h"
#include "databasemapping.h"

void LocationRepository::load(Database &database)
{
    m_database = &database;
    QList<Location> locations;
    QSqlQuery query = database.prepare(DatabaseMapping::locationSelect() + QStringLiteral(" ORDER BY id"));
    if (database.run(query)) {
        while (query.next())
            locations.append(DatabaseMapping::readLocation(query));
    }
    setContent(locations);
    emit notifier()->reset();
}

qint64 LocationRepository::storeInsert(const Location &entity)
{
    if (!m_database)
        return -1;
    QSqlQuery query = m_database->prepare(DatabaseMapping::locationInsert());
    DatabaseMapping::bindLocation(query, entity);
    return m_database->runInsert(query);
}

bool LocationRepository::storeUpdate(const Location &entity)
{
    if (!m_database)
        return false;
    QSqlQuery query = m_database->prepare(DatabaseMapping::locationUpdate());
    DatabaseMapping::bindLocation(query, entity);
    query.addBindValue(entity.id);
    return m_database->runChange(query, QStringLiteral("Location %1").arg(entity.id));
}

bool LocationRepository::storeRemove(qint64 id)
{
    // Only the location goes: the sessions keep its name as their text
    if (!m_database)
        return false;
    QSqlQuery query = m_database->prepare(DatabaseMapping::locationDelete());
    query.addBindValue(id);
    return m_database->runChange(query, QStringLiteral("Location %1").arg(id));
}
