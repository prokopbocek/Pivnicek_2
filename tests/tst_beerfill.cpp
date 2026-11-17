// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "beerfill.h"

#include <QtTest>

#include <algorithm>
#include <set>

namespace {

constexpr qint64 minute = 60 * 1000;

}

class TstBeerFill : public QObject
{
    Q_OBJECT

private slots:
    void fullAtTheBeerAndEmptyAtTheAverage()
    {
        QCOMPARE(BeerFill::state(0, 30), 19);
        QCOMPARE(BeerFill::state(30 * minute, 30), 0);
        QCOMPARE(BeerFill::state(31 * minute, 30), 0);
        QCOMPARE(BeerFill::state(100000 * minute, 30), 0);
    }

    void aNegativeElapsedTimeIsFull()
    {
        // The clock was set back after the beer
        QCOMPARE(BeerFill::state(-1, 30), 19);
        QCOMPARE(BeerFill::state(-5 * 60 * minute, 30), 19);
    }

    void theExampleOfTheDocument()
    {
        // round(19 * (1 - t / A)) for A = 30 minutes
        QCOMPARE(BeerFill::state(5 * minute, 30), 16); // 15.83
        QCOMPARE(BeerFill::state(15 * minute, 30), 10); // 9.5 rounds away from zero
        QCOMPARE(BeerFill::state(25 * minute, 30), 3); // 3.17
    }

    void boundariesOfTheSteps()
    {
        // A = 38 minutes: the glass is one step lower every 2 minutes, the changes are at 1, 3, 5 ... 37 minutes
        constexpr qint64 second = 1000;
        QCOMPARE(BeerFill::state(1 * minute - second, 38), 19);
        QCOMPARE(BeerFill::state(1 * minute + second, 38), 18);
        QCOMPARE(BeerFill::state(3 * minute - second, 38), 18);
        QCOMPARE(BeerFill::state(3 * minute + second, 38), 17);
        QCOMPARE(BeerFill::state(37 * minute - second, 38), 1);
        QCOMPARE(BeerFill::state(37 * minute + second, 38), 0);
    }

    void everyStateIsReachableAndTheStateNeverRises_data()
    {
        QTest::addColumn<double>("average");
        QTest::newRow("1") << 1.0;
        QTest::newRow("19") << 19.0;
        QTest::newRow("30") << 30.0;
        QTest::newRow("45.5") << 45.5;
        QTest::newRow("1000") << 1000.0;
    }

    void everyStateIsReachableAndTheStateNeverRises()
    {
        QFETCH(double, average);
        const qint64 averageMs = qRound64(average * minute);
        std::set<int> seen;
        int previous = BeerFill::maxState;
        // Every 50 ms for the short averages, otherwise about 6000 samples
        const qint64 step = std::max<qint64>(1, averageMs / 6000);
        for (qint64 elapsed = 0; elapsed <= averageMs + step; elapsed += step) {
            const int state = BeerFill::state(elapsed, average);
            QVERIFY2(state >= 0 && state <= BeerFill::maxState, qPrintable(QString::number(state)));
            QVERIFY2(state <= previous, qPrintable(QStringLiteral("rose at %1 ms").arg(elapsed)));
            previous = state;
            seen.insert(state);
        }
        QCOMPARE(int(seen.size()), BeerFill::maxState + 1);
        QCOMPARE(previous, 0);
    }

    void anAverageOfOneMinute()
    {
        QCOMPARE(BeerFill::state(0, 1), 19);
        QCOMPARE(BeerFill::state(30 * 1000, 1), 10); // 9.5
        QCOMPARE(BeerFill::state(minute, 1), 0);
    }

    void noUsableAverageIsEmpty()
    {
        QCOMPARE(BeerFill::state(0, 0), 0);
        QCOMPARE(BeerFill::state(minute, -5), 0);
    }

    void theTimerWakesAtTheNextChange_data()
    {
        QTest::addColumn<double>("average");
        QTest::addColumn<qint64>("elapsed");
        QTest::newRow("start") << 30.0 << qint64(0);
        QTest::newRow("5 min") << 30.0 << 5 * minute;
        QTest::newRow("just before a change") << 38.0 << 1 * minute - 1000;
        QTest::newRow("just after a change") << 38.0 << 1 * minute + 1000;
        QTest::newRow("last state") << 30.0 << 29 * minute;
        QTest::newRow("average of a minute") << 1.0 << qint64(1234);
        QTest::newRow("long average") << 1000.0 << 777 * minute;
    }

    void theTimerWakesAtTheNextChange()
    {
        QFETCH(double, average);
        QFETCH(qint64, elapsed);
        const int state = BeerFill::state(elapsed, average);
        const qint64 wait = BeerFill::msToNextChange(elapsed, average);
        QVERIFY(wait >= 1);
        // At most one step of the glass
        QVERIFY(wait <= qCeil(average * minute / BeerFill::maxState));
        QCOMPARE(BeerFill::state(elapsed + wait - 1, average), state); // not earlier
        QVERIFY(BeerFill::state(elapsed + wait, average) < state); // and at the latest then
    }

    void theTimerStopsWhenTheGlassIsEmpty()
    {
        QCOMPARE(BeerFill::msToNextChange(30 * minute, 30), qint64(-1));
        QCOMPARE(BeerFill::msToNextChange(10000 * minute, 30), qint64(-1));
        QCOMPARE(BeerFill::msToNextChange(0, 0), qint64(-1));
    }

    void aChangedClockIsNoticedWithinAStep()
    {
        // The glass is full after the clock was set back; the next look is not further away than one step
        const qint64 wait = BeerFill::msToNextChange(-5 * 60 * minute, 30);
        QVERIFY(wait >= 1);
        QVERIFY(wait <= qCeil(30.0 * minute / BeerFill::maxState));
    }
};

QTEST_APPLESS_MAIN(TstBeerFill)

#include "tst_beerfill.moc"
