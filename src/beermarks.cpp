// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "beermarks.h"

namespace {

// SplitMix64: a well mixed 64 bit value from a counter
quint64 mix(quint64 value)
{
    value += 0x9E3779B97F4A7C15ULL;
    value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ULL;
    value = (value ^ (value >> 27)) * 0x94D049BB133111EBULL;
    return value ^ (value >> 31);
}

quint64 hash(qint64 checkId, int index)
{
    return mix(mix(static_cast<quint64>(checkId)) + static_cast<quint64>(index));
}

} // namespace

BeerMarks::BeerMarks(QObject *parent)
    : QObject(parent)
{
}

int BeerMarks::shape(qint64 checkId, int index)
{
    if (index < 0)
        index = 0;

    // The first mark is any shape; every other mark is shifted from the previous one by 1..4 places (of 5), so
    // it is never the same as its neighbour
    int result = static_cast<int>(hash(checkId, 0) % kShapeCount);
    for (int i = 1; i <= index; ++i)
        result = (result + 1 + static_cast<int>(hash(checkId, i) % (kShapeCount - 1))) % kShapeCount;
    return result;
}

double BeerMarks::markLength(double pixelDensity)
{
    if (pixelDensity <= 0)
        return 0;
    return kMarkLengthMm * pixelDensity;
}
