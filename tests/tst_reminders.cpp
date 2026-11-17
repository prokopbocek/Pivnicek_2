// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "reminderschedule.h"

#include <QtTest>

// The times of the reminders of a missed beer (SPEC.MD 3.16)

namespace {

constexpr qint64 minute = 60 * 1000;
constexpr qint64 lastBeer = 1'800'000'000'000; // an arbitrary moment

}

class TstReminders : public QObject
{
    Q_OBJECT

private slots:
    void theTimesAreTheAverageAndOneGracePeriodPerNotification_data()
    {
        QTest::addColumn<double>("average");
        QTest::addColumn<int>("grace");
        QTest::addColumn<QList<qint64>>("minutes");
        // last beer + average + k * grace
        QTest::newRow("defaults") << 30.0 << 10 << QList<qint64> { 40, 50, 60 };
        QTest::newRow("short") << 1.0 << 1 << QList<qint64> { 2, 3, 4 };
        QTest::newRow("long grace") << 30.0 << 1000 << QList<qint64> { 1030, 2030, 3030 };
        QTest::newRow("longest average") << 1000.0 << 1000 << QList<qint64> { 2000, 3000, 4000 };
    }

    void theTimesAreTheAverageAndOneGracePeriodPerNotification()
    {
        QFETCH(double, average);
        QFETCH(int, grace);
        QFETCH(QList<qint64>, minutes);
        QCOMPARE(ReminderSchedule::notificationCount(grace), 3);
        for (int k = 1; k <= 3; ++k)
            QCOMPARE(ReminderSchedule::dueTime(lastBeer, average, grace, k), lastBeer + minutes.at(k - 1) * minute);
    }

    void thereAreThreeNotificationsAndThenSilence()
    {
        QCOMPARE(ReminderSchedule::dueTime(lastBeer, 30, 10, 0), qint64(-1));
        QCOMPARE(ReminderSchedule::dueTime(lastBeer, 30, 10, 4), qint64(-1));
        QCOMPARE(ReminderSchedule::dueTime(lastBeer, 30, 10, -1), qint64(-1));

        const qint64 first = lastBeer + 40 * minute;
        QCOMPARE(ReminderSchedule::dueCount(lastBeer, 30, 10, first - 1), 0);
        QCOMPARE(ReminderSchedule::dueCount(lastBeer, 30, 10, first), 1);
        QCOMPARE(ReminderSchedule::dueCount(lastBeer, 30, 10, first + 10 * minute - 1), 1);
        QCOMPARE(ReminderSchedule::dueCount(lastBeer, 30, 10, first + 10 * minute), 2);
        QCOMPARE(ReminderSchedule::dueCount(lastBeer, 30, 10, first + 20 * minute), 3);
        // Paused after the third until another beer is added
        QCOMPARE(ReminderSchedule::dueCount(lastBeer, 30, 10, first + 1000 * 60 * minute), 3);
        QVERIFY(ReminderSchedule::pendingTimes(lastBeer, 30, 10, first + 20 * minute).isEmpty());
    }

    void aGracePeriodOfZeroGivesOneNotification()
    {
        QCOMPARE(ReminderSchedule::notificationCount(0), 1);
        QCOMPARE(ReminderSchedule::dueTime(lastBeer, 30, 0, 1), lastBeer + 30 * minute);
        QCOMPARE(ReminderSchedule::dueTime(lastBeer, 30, 0, 2), qint64(-1));
        QCOMPARE(ReminderSchedule::pendingTimes(lastBeer, 30, 0, lastBeer), QList<qint64>({ lastBeer + 30 * minute }));
        QCOMPARE(ReminderSchedule::dueCount(lastBeer, 30, 0, lastBeer + 24 * 60 * minute), 1);
    }

    void aGracePeriodOfOneThousandKeepsTheSeries()
    {
        QCOMPARE(ReminderSchedule::notificationCount(1000), 3);
        QCOMPARE(ReminderSchedule::dueTime(lastBeer, 1000, 1000, 3), lastBeer + 4000 * minute);
    }

    void onlyWhatIsStillDueIsScheduled()
    {
        // Overdue reminders are not replayed
        const qint64 first = lastBeer + 40 * minute;
        QCOMPARE(ReminderSchedule::pendingTimes(lastBeer, 30, 10, lastBeer),
                 QList<qint64>({ first, first + 10 * minute, first + 20 * minute }));
        QCOMPARE(ReminderSchedule::pendingTimes(lastBeer, 30, 10, first),
                 QList<qint64>({ first + 10 * minute, first + 20 * minute })); // due exactly now: not ahead
        QCOMPARE(ReminderSchedule::pendingTimes(lastBeer, 30, 10, first + 15 * minute),
                 QList<qint64>({ first + 20 * minute }));
    }

    void aNewBeerRestartsTheSeries()
    {
        const qint64 newBeer = lastBeer + 55 * minute; // the series of the old beer is almost through
        const QList<qint64> series = ReminderSchedule::pendingTimes(newBeer, 30, 10, newBeer);
        QCOMPARE(series, QList<qint64>({ newBeer + 40 * minute, newBeer + 50 * minute, newBeer + 60 * minute }));
    }

    void aClockSetBackKeepsEveryNotificationAhead()
    {
        // The clock is before the last beer: nothing is due, everything is scheduled for its time
        QCOMPARE(ReminderSchedule::dueCount(lastBeer, 30, 10, lastBeer - 5 * 60 * minute), 0);
        QCOMPARE(ReminderSchedule::pendingTimes(lastBeer, 30, 10, lastBeer - 5 * 60 * minute).size(), 3);
        // The clock was set forward: what is overdue is dropped
        QCOMPARE(ReminderSchedule::pendingTimes(lastBeer, 30, 10, lastBeer + 5 * 60 * minute).size(), 0);
    }

    void theAverageIsRoundedToAMillisecond()
    {
        QCOMPARE(ReminderSchedule::dueTime(lastBeer, 0.5, 1, 1), lastBeer + 30 * 1000 + minute);
    }
};

QTEST_APPLESS_MAIN(TstReminders)

#include "tst_reminders.moc"
