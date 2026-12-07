// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "entry.h"

Entry Entry::fromItem(const Item &item, int count)
{
    Entry entry;
    entry.itemId = item.id;
    entry.count = count;
    entry.item = item; // the values of the item (the id stays out)
    return entry;
}

Item Entry::asItem() const
{
    Item result;
    static_cast<ItemValues &>(result) = item;
    result.id = itemId;
    return result;
}
