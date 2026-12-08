// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "check.h"
#include "irepository.h"

#include <QList>

class Database;

// The checks (table guest_check). Loaded eagerly by load(); without a database every write fails.
//
// update() writes the type and the average beer consumption time; when the primary entry differs from the stored one it is
// changed too, which only a beer check and one of its own entries accept (otherwise the write fails). A new check has no
// primary entry: which entry is the primary one is decided by BeerCheckRulesService.
// Removing a check deletes its entries in the database (cascade); Repositories drops them from the entry repository.
class CheckRepository : public IRepository<Check>
{
public:
    // Reads all the checks (replaces the content) and writes through `database` from now on; notifies reset()
    void load(Database &database);

    // The checks of the session in id order
    QList<Pointer> ofSession(qint64 sessionId) const;
    // The check of the guest in the session (the guest has one check per session in this version); null when there is none
    Pointer of(qint64 sessionId, qint64 guestId) const;

    // Drops the checks of a session that was removed (no write: the database deleted them with the session)
    void discardOfSession(qint64 sessionId);

protected:
    qint64 storeInsert(const Check &entity) override;
    bool storeUpdate(const Check &entity) override;
    bool storeRemove(qint64 id) override;
    void prepareStored(Check &entity) override;

private:
    // Makes the entry the primary entry of the check (false for another type of check or an entry of another check)
    bool writePrimaryEntry(qint64 checkId, qint64 entryId);

    Database *m_database = nullptr;
};
