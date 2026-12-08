// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "guestrepository.h"

#include "database.h"
#include "databasemapping.h"

void GuestRepository::load(Database &database)
{
    m_database = &database;
    QList<Guest> guests;
    QSqlQuery query = database.prepare(DatabaseMapping::guestSelect() + QStringLiteral(" ORDER BY id"));
    if (database.run(query)) {
        while (query.next())
            guests.append(DatabaseMapping::readGuest(query));
    }
    setContent(guests);
    emit notifier()->reset();
}

qint64 GuestRepository::storeInsert(const Guest &entity)
{
    if (!m_database)
        return -1;
    QSqlQuery query = m_database->prepare(DatabaseMapping::guestInsert());
    DatabaseMapping::bindGuest(query, entity);
    return m_database->runInsert(query);
}

bool GuestRepository::storeUpdate(const Guest &entity)
{
    if (!m_database)
        return false;
    QSqlQuery query = m_database->prepare(DatabaseMapping::guestUpdate());
    DatabaseMapping::bindGuest(query, entity);
    query.addBindValue(entity.id);
    return m_database->runChange(query, QStringLiteral("Guest %1").arg(entity.id));
}

bool GuestRepository::storeRemove(qint64 id)
{
    // Fails for a guest that a session or a check refers to (the foreign key)
    if (!m_database)
        return false;
    QSqlQuery query = m_database->prepare(DatabaseMapping::guestDelete());
    query.addBindValue(id);
    return m_database->runChange(query, QStringLiteral("Guest %1").arg(id));
}
