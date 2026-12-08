// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "item.h"

#include <QList>

// One row of a check (an entity, SPEC.MD 2.4): a counter, the item it was made from and the history of its additions. It
// refers to its check and its item by id.
struct Entry
{
    qint64 id = -1;      // -1 = not stored yet
    qint64 checkId = -1; // the check the entry is on
    qint64 itemId = -1;  // the item the entry was made from; -1 = none (the item was deleted, or it is not stored yet)
    int count = 1;
    int position = 0; // the row order on the check (given by the database when the entry is added)
    // The times of the additions to the entry, oldest first (milliseconds since the epoch, UTC): the creation of the entry
    // with counter 1 and every "+" (SPEC.MD 3.14). There is no entity for one addition.
    QList<qint64> additionTimes;
    // The values of the item the entry shows. In an open check they are the current values of the item (the repository keeps
    // them in step); in a closed check, and without an item, they are the values stored with the entry.
    ItemValues item;

    // The item of the entry as an item: its stored values with the id of the item it was made from
    Item asItem() const;
    // A new entry (not stored) with the values of the item
    static Entry fromItem(const Item &item, int count = 1);
};
