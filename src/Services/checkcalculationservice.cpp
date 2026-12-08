// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "checkcalculationservice.h"

double CheckCalculationService::entryTotal(const Entry &entry)
{
    return entry.item.price && *entry.item.price > 0 ? *entry.item.price * entry.count : 0.0;
}

double CheckCalculationService::total(const QList<Entry> &entries)
{
    double sum = 0;
    for (const Entry &entry : entries)
        sum += entryTotal(entry);
    return sum;
}
