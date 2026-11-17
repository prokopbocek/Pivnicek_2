// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "beerrecord.h"

#include <algorithm>

namespace {

constexpr double millisecondsPerMinute = 60.0 * 1000.0;

}

double BeerRecords::averageConsumptionMinutes(double startValue, std::optional<qint64> editedAt,
                                              const QList<qint64> &recordTimes)
{
    // Only the last three records that count are needed, so the cost does not grow with the number of beers
    QList<qint64> counted;
    for (auto it = recordTimes.crbegin(); it != recordTimes.crend() && counted.size() < 3; ++it) {
        if (!editedAt || *it > *editedAt)
            counted.prepend(*it);
    }

    double average = startValue;
    if (counted.size() == 2) {
        const double d1 = (counted[1] - counted[0]) / millisecondsPerMinute;
        average = (startValue + d1) / 2;
    } else if (counted.size() == 3) {
        const double d1 = (counted[1] - counted[0]) / millisecondsPerMinute;
        const double d2 = (counted[2] - counted[1]) / millisecondsPerMinute;
        average = (d1 + d2) / 2;
    }
    return std::clamp(average, minAverageMinutes, maxAverageMinutes);
}
