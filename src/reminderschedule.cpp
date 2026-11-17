// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "reminderschedule.h"

#include <cmath>

namespace {

constexpr qint64 millisecondsPerMinute = 60 * 1000;

}

int ReminderSchedule::notificationCount(int graceMinutes)
{
    return graceMinutes > 0 ? maxNotifications : 1;
}

qint64 ReminderSchedule::dueTime(qint64 lastBeerAtMs, double averageMinutes, int graceMinutes, int k)
{
    if (k < 1 || k > notificationCount(graceMinutes))
        return -1;
    const qint64 averageMs = std::llround(averageMinutes * static_cast<double>(millisecondsPerMinute));
    return lastBeerAtMs + averageMs + k * static_cast<qint64>(graceMinutes) * millisecondsPerMinute;
}

int ReminderSchedule::dueCount(qint64 lastBeerAtMs, double averageMinutes, int graceMinutes, qint64 nowMs)
{
    int count = 0;
    for (int k = 1; k <= notificationCount(graceMinutes); ++k) {
        if (dueTime(lastBeerAtMs, averageMinutes, graceMinutes, k) <= nowMs)
            count = k;
    }
    return count;
}

QList<qint64> ReminderSchedule::pendingTimes(qint64 lastBeerAtMs, double averageMinutes, int graceMinutes, qint64 nowMs)
{
    QList<qint64> times;
    for (int k = 1; k <= notificationCount(graceMinutes); ++k) {
        const qint64 due = dueTime(lastBeerAtMs, averageMinutes, graceMinutes, k);
        if (due > nowMs)
            times.append(due);
    }
    return times;
}
