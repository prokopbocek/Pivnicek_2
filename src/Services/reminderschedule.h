// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QList>
#include <QtTypes>

// The times of the reminders of a missed beer (SPEC.MD 3.16). The first reminder is due when the last beer record, the
// average beer consumption time and the beer grace period have elapsed; the second comes after another grace period,
// the third after one more, and then the reminders are paused until another beer is added. With a grace period of 0
// there is only one reminder. Pure logic, all times are milliseconds since the epoch.
class ReminderSchedule
{
public:
    // The reminders of one series
    static constexpr int maxNotifications = 3;

    // The number of reminders of a series for a grace period: 1 for 0 (no further grace period to wait for), else 3
    static int notificationCount(int graceMinutes);

    // The due time of the `k`-th reminder (k = 1 ... notificationCount): `lastBeerAtMs` + the average + k grace
    // periods. -1 for a k that is not part of the series.
    static qint64 dueTime(qint64 lastBeerAtMs, double averageMinutes, int graceMinutes, int k);

    // The number of reminders that are due at `nowMs` (0 ... notificationCount); a clock set back before the last beer
    // gives 0
    static int dueCount(qint64 lastBeerAtMs, double averageMinutes, int graceMinutes, qint64 nowMs);

    // The due times that are still ahead of `nowMs`, in order: what is to be scheduled. A reminder that is overdue is
    // not replayed.
    static QList<qint64> pendingTimes(qint64 lastBeerAtMs, double averageMinutes, int graceMinutes, qint64 nowMs);
};
