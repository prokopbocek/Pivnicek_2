// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "check.h"
#include "entry.h"
#include "item.h"

#include <QList>
#include <QtTypes>

class Repositories;

// The rules of a beer check (SPEC.MD 3.8): only the categories beer, wine and drink, one entry per item, the first entry is
// the primary entry, removing the primary entry makes the first entry primary, the last entry cannot be removed. Stateless:
// everything is passed in. The repositories keep only the storage; every write to the entries of a check goes through here.
// An operation on the repositories joins the transaction that is active, otherwise it makes its own (several writes are one
// change); a write that breaks a rule fails (with a warning) and changes nothing. Another type of check than the beer check has
// no rules: the operations then write straight through.
class BeerCheckRulesService
{
public:
    // The changes of the entries of one beer check that are applied together (the check editing dialog, SPEC.MD 3.14)
    struct EntryChanges
    {
        // The ids of the entries that are removed
        QList<qint64> removedEntryIds;
        // The items that are added as new entries with counter 1 (in this order, after the existing entries)
        QList<Item> addedItems;
        // The primary entry after the change: an entry that stays (primaryEntryId), or the added item with the index
        // primaryAddedIndex when that is not negative
        qint64 primaryEntryId = -1;
        int primaryAddedIndex = -1;
        // The time of the first addition of every added entry (milliseconds since the epoch)
        qint64 additionTime = 0;
    };

    // ---- The rules on values (no repository) ----

    // True for the categories a beer check accepts (beer, wine and drink, not food)
    static bool acceptsCategory(ItemCategory::Value category);
    // True when an entry made from the item is on the list already (an entry whose item was deleted has no id to compare)
    static bool containsItem(const QList<Entry> &entries, qint64 itemId);
    // True when the item can be added to a beer check that has these entries: its category is accepted and it is not there yet
    static bool canAddItem(const QList<Entry> &entries, const Item &item);
    // True when an entry can be removed from a beer check that has `entryCount` entries (the last one cannot)
    static bool canRemoveEntry(qsizetype entryCount);
    // The row of the primary entry after the row `removedRow` was removed from a list whose primary row is `primaryRow`
    // (removing the primary entry makes the first entry primary)
    static int primaryRowAfterRemoval(int primaryRow, int removedRow);

    // ---- The writes ----

    // Adds the entry to its check and returns its id (-1 on failure). The first entry of a beer check becomes its primary entry.
    static qint64 addEntry(Repositories &repositories, const Entry &entry);
    // Writes the changed entry; an entry of a beer check keeps the rules when it gets another item or category
    static bool updateEntry(Repositories &repositories, const Entry &entry);
    // Removes the entry; removing the primary entry of a beer check makes the first entry primary
    static bool removeEntry(Repositories &repositories, qint64 entryId);
    // Applies the changes to the entries of the beer check as a whole: validated first (the rules apply to the result, so an
    // item of a removed entry can be added again), then written
    static bool applyChanges(Repositories &repositories, qint64 checkId, const EntryChanges &changes);
};
