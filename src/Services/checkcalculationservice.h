// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "entry.h"

#include <QList>

// The calculations over the entries of a check (SPEC.MD 3.17 rule 9). Stateless: everything is passed in.
class CheckCalculationService
{
public:
    // The price of one entry: `price × count`; an entry without a price (or with a price of 0) counts 0
    static double entryTotal(const Entry &entry);

    // The total of a check: the sum of `entryTotal` over its entries; 0 for an empty check
    static double total(const QList<Entry> &entries);
};
