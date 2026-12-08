// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "guest.h"
#include "irepository.h"

class Database;

// The guests (table guest). Loaded eagerly by load(); without a database every write fails. A guest that a session refers
// to cannot be removed (the write fails).
class GuestRepository : public IRepository<Guest>
{
public:
    // Reads all the guests (replaces the content) and writes through `database` from now on; notifies reset()
    void load(Database &database);

    // The implicit guest: the first one (null when there is none)
    Pointer first() const { return isEmpty() ? Pointer() : *begin(); }

protected:
    qint64 storeInsert(const Guest &entity) override;
    bool storeUpdate(const Guest &entity) override;
    bool storeRemove(qint64 id) override;

private:
    Database *m_database = nullptr;
};
