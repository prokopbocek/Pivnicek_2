// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "irepository.h"
#include "item.h"

class Database;

// The menu: the configured items (table menu_item). Loaded eagerly by load(); without a database every write fails.
class ItemRepository : public IRepository<Item>
{
public:
    // Reads all the items (replaces the content) and writes through `database` from now on; notifies reset()
    void load(Database &database);

protected:
    qint64 storeInsert(const Item &entity) override;
    bool storeUpdate(const Item &entity) override;
    bool storeRemove(qint64 id) override;

private:
    Database *m_database = nullptr;
};
