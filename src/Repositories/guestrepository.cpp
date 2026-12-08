// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "guestrepository.h"

#include "database.h"

void GuestRepository::load(Database &database)
{
    m_database = &database;
    setContent(database.guests());
    emit notifier()->reset();
}

qint64 GuestRepository::storeInsert(const Guest &entity)
{
    return m_database ? m_database->insertGuest(entity) : -1;
}

bool GuestRepository::storeUpdate(const Guest &entity)
{
    return m_database && m_database->updateGuest(entity);
}

bool GuestRepository::storeRemove(qint64 id)
{
    return m_database && m_database->removeGuest(id);
}
