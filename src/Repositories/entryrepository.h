// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "entry.h"
#include "irepository.h"

#include <QList>

#include <memory>

class Database;

// The entries of the checks (tables check_entry and entry_record). Loaded eagerly by load(); without a database every write
// fails. The addition times are part of the Entry (Q54): add() writes the times it carries, update() writes the difference (the
// removed tail of the old list is deleted, the new tail inserted).
//
// Storage only: the rules of a beer check (SPEC.MD 3.8) are BeerCheckRulesService's, which every write to the entries of a
// check goes through. The repository keeps its own integrity: an entry belongs to a check, cannot move to another one and has no
// negative counter.
class EntryRepository : public IRepository<Entry>
{
public:
    // Reads all the entries with their addition times (replaces the content) and writes through `database` from now on;
    // notifies reset()
    void load(Database &database);

    // The entries of the check in row order
    QList<Pointer> ofCheck(qint64 checkId) const;

    // Drops the entries of a check that was removed (no write: the database deleted them with the check)
    void discardOfCheck(qint64 checkId);
    // Clears the reference of the entries to an item that was deleted (no write: the database did it); they keep their values
    void forgetItem(qint64 itemId);

protected:
    qint64 storeInsert(const Entry &entity) override;
    bool storeUpdate(const Entry &entity) override;
    bool storeRemove(qint64 id) override;
    void prepareStored(Entry &entity) override;

private:
    // Writes one addition time of the entry; false on failure
    bool insertTime(qint64 entryId, qint64 time);
    bool removeLastTime(qint64 entryId);

    Database *m_database = nullptr;
};
