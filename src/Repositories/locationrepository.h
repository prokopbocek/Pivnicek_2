// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "irepository.h"
#include "location.h"

class Database;

// The locations (table location). Loaded eagerly by load(); without a database every write fails.
class LocationRepository : public IRepository<Location>
{
public:
    // Reads all the locations (replaces the content) and writes through `database` from now on; notifies reset()
    void load(Database &database);

protected:
    qint64 storeInsert(const Location &entity) override;
    bool storeUpdate(const Location &entity) override;
    bool storeRemove(qint64 id) override;

private:
    Database *m_database = nullptr;
};
