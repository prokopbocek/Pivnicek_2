// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "itemrepository.h"

#include "database.h"

void ItemRepository::load(Database &database)
{
    m_database = &database;
    setContent(database.menuItems());
    emit notifier()->reset();
}

qint64 ItemRepository::storeInsert(const Item &entity)
{
    return m_database ? m_database->insertMenuItem(entity) : -1;
}

bool ItemRepository::storeUpdate(const Item &entity)
{
    return m_database && m_database->updateMenuItem(entity);
}

bool ItemRepository::storeRemove(qint64 id)
{
    return m_database && m_database->removeMenuItem(id);
}
