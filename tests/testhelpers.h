// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "database.h"

namespace TestHelpers {

// Gives the entry the item it is made from: the id of the item and its values
inline void setItem(Entry &entry, const Item &item)
{
    entry.itemId = item.id;
    entry.item = item;
}

// Writes the check (its type and average) and makes `item` its primary entry with the counter, as the beer check of a started
// session has it: the first entry of a beer check is its primary entry. A check that has a primary entry keeps it: only
// its counter is written. Returns false when something could not be written.
inline bool storeBeerCheck(Database &db, Check &check, const Item &item, int count)
{
    if (!db.updateGuestCheck(check))
        return false;
    if (check.primaryEntryId >= 0)
        return db.setCheckEntryCount(check.primaryEntryId, count);
    const qint64 id = db.insertCheckEntry(check.id, Entry::fromItem(item, count));
    if (id < 0)
        return false;
    check.primaryEntryId = id;
    return true;
}

// The primary entry of the check (empty when the check has none)
inline std::optional<Entry> primaryEntry(const Database &db, const std::optional<Check> &check)
{
    if (!check || check->primaryEntryId < 0)
        return std::nullopt;
    for (const Entry &entry : db.checkEntries(check->id)) {
        if (entry.id == check->primaryEntryId)
            return entry;
    }
    return std::nullopt;
}

} // namespace TestHelpers
