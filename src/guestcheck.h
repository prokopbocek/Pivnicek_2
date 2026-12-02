// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "guest.h"
#include "item.h"

#include <optional>

// The type of a check (SPEC.MD 2.4). A check of a new session is Unknown until the session is started.
enum class CheckType {
    Unknown = 0,
    Standard = 1, // entries, each with a counter (3.3)
    Beer = 2,     // one beer only, a counter and tally marks (3.8)
};

// The check of a guest in a session. A standard check has entries (CheckEntryData, which refer to the check by id);
// a beer check has the chosen beer (a snapshot of the item, like an entry) and the number of counted beers.
struct GuestCheck
{
    qint64 id = -1; // -1 = not stored yet
    qint64 sessionId = -1;
    qint64 guestId = -1;
    CheckType type = CheckType::Unknown;
    std::optional<MenuItemData> beer; // item.id = originating menu item, -1 when it was deleted
    int beerCount = 0;
    // The average beer consumption time of a beer check: the starting value of the calculation from the beer records
    // (SPEC.MD 3.14). It is copied from the guest when the beer check is started and never follows the guest later.
    double avgBeerMinutes = Guest::defaultAvgBeerMinutes;
    // When avgBeerMinutes was last overridden (milliseconds since the epoch, UTC); empty = never, all records count
    std::optional<qint64> avgEditedAt;

    // The stored number of a type, or Unknown for an unknown number
    static CheckType typeFromInt(int value);
};
