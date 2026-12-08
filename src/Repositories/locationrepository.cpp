// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "locationrepository.h"

#include "database.h"

void LocationRepository::load(Database &database)
{
    m_database = &database;
    setContent(database.locations());
    emit notifier()->reset();
}

qint64 LocationRepository::storeInsert(const Location &entity)
{
    return m_database ? m_database->insertLocation(entity.name) : -1;
}

bool LocationRepository::storeUpdate(const Location &entity)
{
    return m_database && m_database->updateLocation(entity);
}

bool LocationRepository::storeRemove(qint64 id)
{
    return m_database && m_database->removeLocation(id);
}
