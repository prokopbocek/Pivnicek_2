// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "entry.h"
#include "irepository.h"

#include <QList>

#include <functional>
#include <memory>
#include <optional>

class Database;

// The entries of the checks (tables check_entry and entry_record). Loaded eagerly by load(); without a database every write
// fails. The addition times are part of the Entry (Q54): add() writes the times it carries, update() writes the difference (the
// removed tail of the old list is deleted, the new tail inserted).
//
// Storage only: the rules of a beer check (SPEC.MD 3.8) are BeerCheckRulesService's, which every write to the entries of a
// check goes through. The repository keeps its own integrity: an entry belongs to a check, cannot move to another one and has no
// negative counter.
//
// What an entry shows (Phase 4.2, 35t): the entry of an open check shows the current values of its item, the entry of a closed
// check (or of a deleted item) shows its stored values. The repository does not know the checks, the sessions and the items, so
// the holder tells it through a value source; the in-memory entry always holds the values it shows, so every consumer reads them
// from `Entry::item`. The database holds the values of the last freeze (freezeOfCheck(), the deletion of an item).
class EntryRepository : public IRepository<Entry>
{
public:
    // The values the entry shows now instead of its stored ones; empty = the stored values
    using ValueSource = std::function<std::optional<ItemValues>(const Entry &)>;

    // Without a source every entry shows its stored values
    void setValueSource(ValueSource source) { m_valueSource = std::move(source); }
    // Reads all the entries with their addition times (replaces the content) and writes through `database` from now on;
    // notifies reset()
    void load(Database &database);

    // The entries of the check in row order
    QList<Pointer> ofCheck(qint64 checkId) const;

    // The item of the id changed: the entries that show it take its values (no write); notifies changed() of those that differ
    void followItem(qint64 itemId);
    // Writes the shown values of the entries of the check to the database: the stored values of an entry of a check that is
    // about to be closed. False when a write failed.
    bool freezeOfCheck(qint64 checkId);

    // Drops the entries of a check that was removed (no write: the database deleted them with the check)
    void discardOfCheck(qint64 checkId);
    // Clears the reference of the entries to an item that was deleted (no write: the database did it); they keep their values
    void forgetItem(qint64 itemId);

protected:
    qint64 storeInsert(const Entry &entity) override;
    bool storeUpdate(const Entry &entity) override;
    bool storeRemove(qint64 id) override;
    void prepareStored(Entry &entity) override;
    void prepareUpdated(Entry &entity) override;

private:
    // Gives the entry the values it shows
    void showValues(Entry &entry) const;

    // Writes one addition time of the entry; false on failure
    bool insertTime(qint64 entryId, qint64 time);
    bool removeLastTime(qint64 entryId);

    Database *m_database = nullptr;
    ValueSource m_valueSource;
};
