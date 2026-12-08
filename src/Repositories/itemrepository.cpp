// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "itemrepository.h"

#include "database.h"
#include "databasemapping.h"

void ItemRepository::load(Database &database)
{
    m_database = &database;
    QList<Item> items;
    QSqlQuery query = database.prepare(DatabaseMapping::itemSelect() + QStringLiteral(" ORDER BY id"));
    if (database.run(query)) {
        while (query.next())
            items.append(DatabaseMapping::readItem(query));
    }
    setContent(items);
    emit notifier()->reset();
}

qint64 ItemRepository::storeInsert(const Item &entity)
{
    if (!m_database)
        return -1;
    QSqlQuery query = m_database->prepare(DatabaseMapping::itemInsert());
    DatabaseMapping::bindItem(query, entity);
    return m_database->runInsert(query);
}

bool ItemRepository::storeUpdate(const Item &entity)
{
    if (!m_database)
        return false;
    QSqlQuery query = m_database->prepare(DatabaseMapping::itemUpdate());
    DatabaseMapping::bindItem(query, entity);
    query.addBindValue(entity.id);
    return m_database->runChange(query, QStringLiteral("Menu item %1").arg(entity.id));
}

bool ItemRepository::storeRemove(qint64 id)
{
    // The entries made from the item keep their stored values and lose the reference to it (the foreign key)
    if (!m_database)
        return false;
    QSqlQuery query = m_database->prepare(DatabaseMapping::itemDelete());
    query.addBindValue(id);
    return m_database->runChange(query, QStringLiteral("Menu item %1").arg(id));
}
