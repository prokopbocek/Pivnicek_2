// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QList>
#include <QtTypes>

#include <optional>

// The time at which one beer was added to a beer check (SPEC.MD 3.14)
struct BeerRecord
{
    qint64 id = -1; // -1 = not stored yet
    qint64 checkId = -1;
    // Milliseconds since the epoch, UTC (safe against time zone and daylight saving changes)
    qint64 addedAt = 0;
};

namespace BeerRecords {

// The limits of the average beer consumption time in minutes (SPEC.MD 3.13 and 3.14)
constexpr double minAverageMinutes = 1;
constexpr double maxAverageMinutes = 1000;

// The average beer consumption time of a guest in a beer check in minutes (SPEC.MD 3.14, Q23). It is a pure function
// of the configured value (startValue, A0) and of the times of the beer records of the check (in the order in which
// they were added): only the records added after editedAt (when the value was last edited in the guest dialog; empty =
// all records) count. With no or one such record the result is the starting value, with two it is (A0 + d1) / 2
// and with three or more it is the mean of the last two intervals (d1 + d2) / 2. The result is kept between
// minAverageMinutes and maxAverageMinutes.
double averageConsumptionMinutes(double startValue, std::optional<qint64> editedAt, const QList<qint64> &recordTimes);

} // namespace BeerRecords
