// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "check.h"
#include "entry.h"
#include "irepository.h"

#include <QList>

#include <memory>

class CheckRepository;
class Database;

// The entries of the checks (tables check_entry and entry_record). Loaded eagerly by load(); without a database every write
// fails. The addition times are part of the Entry (Q54): add() writes the times it carries, update() writes the difference (the
// removed tail of the old list is deleted, the new tail inserted).
//
// The rules of a beer check (SPEC.MD 3.8) apply to the writes (until BeerCheckRulesService takes them over): only the categories beer, wine and drink, one entry per item (also when update() gives an entry an item), the first
// entry is the primary entry, removing the primary entry makes the first entry primary, the last entry cannot be removed. A
// write that breaks them fails and changes nothing. The primary entry lives in the Check: after every write the check
// repository (setChecks()) is told to read it again.
class EntryRepository : public IRepository<Entry>
{
public:
    // Reads all the entries with their addition times (replaces the content) and writes through `database` from now on;
    // notifies reset()
    void load(Database &database);
    // The check repository that is kept in step with the primary entries (not owned)
    void setChecks(CheckRepository *checks) { m_checks = checks; }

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
    void afterChange(const Entry &entity) override;

private:
    // The rules of a beer check for an entry (SPEC.MD 3.8): only the categories beer, wine and drink and one entry per item.
    // True for an entry of another check; false (recorded in the database error) when the entry breaks a rule.
    // `exceptEntryId` is the entry that is being changed (it does not count as a duplicate of itself).
    bool acceptsEntry(const Check *check, const Entry &entry, qint64 exceptEntryId = -1) const;
    // The beer check of the id, null for any other check
    const Check *beerCheck(qint64 checkId) const;
    // Writes one addition time of the entry; false on failure
    bool insertTime(qint64 entryId, qint64 time);
    bool removeLastTime(qint64 entryId);

    Database *m_database = nullptr;
    CheckRepository *m_checks = nullptr;
};
