// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "itemrepository.h"

#include "database.h"
#include "databasemapping.h"
#include "databasewritescope.h"
#include "session.h"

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
    // The entries made from the item lose the reference to it (the foreign key) and keep their stored values; the entries of an
    // open check show the current values of the item, so they store them first (Q49)
    if (!m_database)
        return false;
    DatabaseWriteScope scope(*m_database);
    if (!scope.isValid())
        return false;
    QSqlQuery freeze = m_database->prepare(DatabaseMapping::itemFreezeEntries());
    freeze.addBindValue(id);
    freeze.addBindValue(static_cast<int>(SessionState::Closed));
    if (!m_database->run(freeze))
        return false;
    QSqlQuery query = m_database->prepare(DatabaseMapping::itemDelete());
    query.addBindValue(id);
    if (!m_database->runChange(query, QStringLiteral("Menu item %1").arg(id)))
        return false;
    return scope.commit();
}
