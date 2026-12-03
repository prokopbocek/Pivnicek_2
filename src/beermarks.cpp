// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "beermarks.h"

#include "item.h"

#include <algorithm>
#include <limits>

namespace {

// SplitMix64: a well mixed 64 bit value from a counter
quint64 mix(quint64 value)
{
    value += 0x9E3779B97F4A7C15ULL;
    value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ULL;
    value = (value ^ (value >> 27)) * 0x94D049BB133111EBULL;
    return value ^ (value >> 31);
}

quint64 hash(qint64 seed, int index)
{
    return mix(mix(static_cast<quint64>(seed)) + static_cast<quint64>(index));
}

} // namespace

BeerMarks::BeerMarks(QObject *parent)
    : QObject(parent)
{
}

int BeerMarks::shape(qint64 seed, int index)
{
    if (index < 0)
        index = 0;

    // The first mark is any shape; every other mark is shifted from the previous one by 1..4 places (of 5), so
    // it is never the same as its neighbour
    int result = static_cast<int>(hash(seed, 0) % kShapeCount);
    for (int i = 1; i <= index; ++i)
        result = (result + 1 + static_cast<int>(hash(seed, i) % (kShapeCount - 1))) % kShapeCount;
    return result;
}

int BeerMarks::markSet(int category)
{
    switch (category) {
    case ItemCategory::Wine:
        return kVees;
    case ItemCategory::Drink:
        return kMen;
    default:
        return kBars;
    }
}

int BeerMarks::mark(int category, qint64 seed, int index)
{
    return markSet(category) * kShapeCount + shape(seed, index);
}

QList<int> BeerMarks::marks(const QList<int> &categories, const QList<qint64> &seeds, const QList<int> &counts,
                            const QList<QList<qint64>> &times)
{
    struct Unit
    {
        qint64 time;
        qsizetype entry;
        int index;
    };

    QList<Unit> units;
    const qsizetype entries = qMin(categories.size(), qMin(seeds.size(), counts.size()));
    for (qsizetype entry = 0; entry < entries; ++entry) {
        const QList<qint64> entryTimes = entry < times.size() ? times.at(entry) : QList<qint64>();
        for (int index = 0; index < counts.at(entry); ++index) {
            // A unit without a record is older than any history
            units.append({index < entryTimes.size() ? entryTimes.at(index) : std::numeric_limits<qint64>::min(), entry, index});
        }
    }
    std::stable_sort(units.begin(), units.end(), [](const Unit &a, const Unit &b) { return a.time < b.time; });

    QList<int> result;
    result.reserve(units.size());
    for (const Unit &unit : std::as_const(units))
        result.append(mark(categories.at(unit.entry), seeds.at(unit.entry), unit.index));
    return result;
}

QString BeerMarks::source(int mark)
{
    static const char *const prefixes[kSetCount] = {"mark", "wine", "drink"};
    const int set = qBound(0, mark / kShapeCount, kSetCount - 1);
    return QStringLiteral("qrc:/qt/qml/Pivnicek/marks/%1%2.svg")
        .arg(QLatin1StringView(prefixes[set]))
        .arg(qBound(0, mark % kShapeCount, kShapeCount - 1) + 1);
}

double BeerMarks::aspect(int mark)
{
    // The bars are drawn on a 1:5 sheet, the V and the man on a 2:5 one
    return mark / kShapeCount == kBars ? 0.2 : 0.4;
}

double BeerMarks::markLength(double pixelDensity)
{
    if (pixelDensity <= 0)
        return 0;
    return kMarkLengthMm * pixelDensity;
}
